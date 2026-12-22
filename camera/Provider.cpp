#include "Camera.h"

#include <android/hardware/camera/provider/2.6/ICameraProvider.h>
#include <android/hardware/camera/provider/2.6/ICameraProviderCallback.h>
#include <android/hardware/camera/provider/BnCameraProviderCallback.h>
#include <android/hardware/camera/provider/ICameraProvider.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>

#include <map>
#include <mutex>

namespace shiba
{
namespace provider = camera::provider;
namespace v24 = provider::V2_4;
namespace v26 = provider::V2_6;

std::string hidlName(const std::string& name)
{
    return "device@3.5/internal/" + name.substr(name.rfind('/') + 1);
}

class Device : public v35::ICameraDevice
{
    sp<device::ICameraDevice> _device;

  public:
    explicit Device(const sp<device::ICameraDevice>& device) : _device(device) {}

    Return<void> getResourceCost(getResourceCost_cb cb) override
    {
        camera::common::CameraResourceCost cost;
        auto status = _device->getResourceCost(&cost);
        common::CameraResourceCost result{};
        result.resourceCost = cost.resourceCost;
        result.conflictingDevices.resize(cost.conflictingDevices.size());

        for (size_t i = 0; i < cost.conflictingDevices.size(); i++)
            result.conflictingDevices[i] = hidlName(cost.conflictingDevices[i]);

        cb(toHidl(status), result);

        return Void();
    }

    static Status filtered(Status status, device::CameraMetadata& data)
    {
        if (!filterMetadata(data.metadata))
            return Status::INTERNAL_ERROR;

        filterFormats(data.metadata);

        return status;
    }

    Return<void> getCameraCharacteristics(getCameraCharacteristics_cb cb) override
    {
        device::CameraMetadata data;
        auto status = filtered(toHidl(_device->getCameraCharacteristics(&data)), data);
        cb(status, data.metadata);

        return Void();
    }

    Return<void> getPhysicalCameraCharacteristics(const hidl_string& id,
                                                  getPhysicalCameraCharacteristics_cb cb) override
    {
        device::CameraMetadata data;
        auto status = filtered(toHidl(_device->getPhysicalCameraCharacteristics(id.c_str(), &data)), data);
        cb(status, data.metadata);

        return Void();
    }

    Return<void> isStreamCombinationSupported(const v34::StreamConfiguration& config,
                                              isStreamCombinationSupported_cb cb) override
    {
        bool supported = false;
        auto status = _device->isStreamCombinationSupported(toAidl(config, 0), &supported);
        cb(toHidl(status), supported);

        return Void();
    }

    Return<Status> setTorchMode(common::TorchMode mode) override
    {
        return toHidl(_device->setTorchMode(mode == common::TorchMode::ON));
    }

    Return<void> open(const sp<v32::ICameraDeviceCallback>& callback, open_cb cb) override
    {
        sp<v32::ICameraDeviceSession> session;
        auto status = openSession(_device, callback, &session);
        cb(status, session);

        return Void();
    }

    Return<void> dumpState(const hidl_handle& fd) override
    {
        if (fd.getNativeHandle() && fd->numFds == 1)
            android::IInterface::asBinder(_device)->dump(fd->data[0], {});

        return Void();
    }
};

class CameraNames : public android::RefBase
{
    std::mutex _lock;
    std::map<std::string, std::string> _names;

  public:
    std::string remember(const std::string& name)
    {
        auto key = hidlName(name);
        std::lock_guard<std::mutex> guard(_lock);
        _names[key] = name;

        return key;
    }

    std::string lookup(const std::string& name)
    {
        std::lock_guard<std::mutex> guard(_lock);
        auto it = _names.find(name);

        return it == _names.end() ? "" : it->second;
    }
};

class ProviderCallback : public provider::BnCameraProviderCallback
{
    sp<v24::ICameraProviderCallback> _callback;
    sp<v26::ICameraProviderCallback> _physical;
    sp<CameraNames> _names;

  public:
    ProviderCallback(const sp<v24::ICameraProviderCallback>& callback, const sp<CameraNames>& names)
        : _callback(callback), _physical(v26::ICameraProviderCallback::castFrom(callback).withDefault(nullptr)),
          _names(names)
    {}

    BinderStatus cameraDeviceStatusChange(const std::string& name, int32_t status) override
    {
        _callback->cameraDeviceStatusChange(_names->remember(name), static_cast<common::CameraDeviceStatus>(status))
            .isOk();

        return BinderStatus::ok();
    }

    BinderStatus torchModeStatusChange(const std::string& name, int32_t status) override
    {
        _callback->torchModeStatusChange(_names->remember(name), static_cast<common::TorchModeStatus>(status)).isOk();

        return BinderStatus::ok();
    }

    BinderStatus physicalCameraDeviceStatusChange(const std::string& name, const std::string& id,
                                                  int32_t status) override
    {
        if (_physical)
            _physical
                ->physicalCameraDeviceStatusChange(_names->remember(name), id,
                                                   static_cast<common::CameraDeviceStatus>(status))
                .isOk();

        return BinderStatus::ok();
    }
};

class Provider : public v26::ICameraProvider, public android::IBinder::DeathRecipient
{
    sp<provider::ICameraProvider> _provider;
    sp<CameraNames> _names = new CameraNames();

  public:
    explicit Provider(const sp<provider::ICameraProvider>& provider) : _provider(provider) {}

    void binderDied(const android::wp<android::IBinder>&) override { _exit(1); }

    Return<Status> setCallback(const sp<v24::ICameraProviderCallback>& callback) override
    {
        if (!callback)
            return Status::ILLEGAL_ARGUMENT;

        return toHidl(_provider->setCallback(new ProviderCallback(callback, _names)));
    }

    Return<void> getCameraIdList(getCameraIdList_cb cb) override
    {
        std::vector<std::string> names;
        auto status = _provider->getCameraIdList(&names);
        hidl_vec<hidl_string> result(names.size());

        for (size_t i = 0; i < names.size(); i++)
            result[i] = _names->remember(names[i]);

        cb(toHidl(status), result);

        return Void();
    }

    Return<void> getVendorTags(getVendorTags_cb cb) override
    {
        std::vector<camera::common::VendorTagSection> sections;
        auto status = _provider->getVendorTags(&sections);
        hidl_vec<common::VendorTagSection> result(sections.size());

        for (size_t i = 0; i < sections.size(); i++)
        {
            result[i].sectionName = sections[i].sectionName;
            result[i].tags.resize(sections[i].tags.size());

            for (size_t j = 0; j < sections[i].tags.size(); j++)
            {
                const auto& tag = sections[i].tags[j];
                result[i].tags[j] = {static_cast<uint32_t>(tag.tagId), tag.tagName,
                                     static_cast<common::CameraMetadataType>(tag.tagType)};
            }
        }

        cb(toHidl(status), result);

        return Void();
    }

    Return<void> isSetTorchModeSupported(isSetTorchModeSupported_cb cb) override
    {
        cb(Status::OK, true);

        return Void();
    }

    Return<void> getCameraDeviceInterface_V1_x(const hidl_string&, getCameraDeviceInterface_V1_x_cb cb) override
    {
        cb(Status::OPERATION_NOT_SUPPORTED, nullptr);

        return Void();
    }

    Return<void> getCameraDeviceInterface_V3_x(const hidl_string& name, getCameraDeviceInterface_V3_x_cb cb) override
    {
        auto id = _names->lookup(name.c_str());
        sp<device::ICameraDevice> camera;
        Status status =
            id.empty() ? Status::ILLEGAL_ARGUMENT : toHidl(_provider->getCameraDeviceInterface(id, &camera));

        if (status == Status::OK && !camera)
            status = Status::INTERNAL_ERROR;

        cb(status, camera ? new Device(camera) : nullptr);

        return Void();
    }

    Return<void> getConcurrentStreamingCameraIds(getConcurrentStreamingCameraIds_cb cb) override
    {
        std::vector<provider::ConcurrentCameraIdCombination> combinations;
        auto status = _provider->getConcurrentCameraIds(&combinations);
        hidl_vec<hidl_vec<hidl_string>> result(combinations.size());

        for (size_t i = 0; i < combinations.size(); i++)
        {
            const auto& ids = combinations[i].combination;
            result[i].resize(ids.size());

            for (size_t j = 0; j < ids.size(); j++)
                result[i][j] = ids[j];
        }

        cb(toHidl(status), result);

        return Void();
    }

    Return<void> isConcurrentStreamCombinationSupported(const hidl_vec<v26::CameraIdAndStreamCombination>& configs,
                                                        isConcurrentStreamCombinationSupported_cb cb) override
    {
        std::vector<provider::CameraIdAndStreamCombination> requested(configs.size());

        for (size_t i = 0; i < configs.size(); i++)
        {
            requested[i].cameraId = configs[i].cameraId.c_str();
            requested[i].streamConfiguration = toAidl(configs[i].streamConfiguration, 0);
        }

        bool supported = false;
        auto status = _provider->isConcurrentStreamCombinationSupported(requested, &supported);
        cb(toHidl(status), supported);

        return Void();
    }

    Return<void> notifyDeviceStateChange(uint64_t state) override
    {
        _provider->notifyDeviceStateChange(state);

        return Void();
    }
};
}

int main()
{
    android::ProcessState::self()->setThreadPoolMaxThreadCount(6);
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(6, true);

    auto service = android::waitForVintfService<shiba::provider::ICameraProvider>(android::String16("internal/0"));
    if (!service)
        return 1;

    android::sp<shiba::Provider> provider = new shiba::Provider(service);

    if (android::IInterface::asBinder(service)->linkToDeath(provider) != android::OK)
        return 1;

    if (provider->registerAsService("internal/0") != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
