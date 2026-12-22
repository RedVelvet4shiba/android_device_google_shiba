#include "../include/DeathHandler.h"

#include <android/hardware/thermal/2.0/IThermal.h>
#include <android/hardware/thermal/BnThermalChangedCallback.h>
#include <android/hardware/thermal/IThermal.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>

#include <cmath>
#include <mutex>
#include <unistd.h>

namespace
{
using android::sp;
using android::binder::Status;
using android::hardware::Return;
using android::hardware::Void;

namespace aidl = android::hardware::thermal;
namespace V1_0 = android::hardware::thermal::V1_0;
namespace V2_0 = android::hardware::thermal::V2_0;
using V1_0::ThermalStatus;
using V1_0::ThermalStatusCode;
using Listener = V2_0::IThermalChangedCallback;
using V2_0::TemperatureType;

ThermalStatus result(const Status& status)
{
    if (!status.isOk())
        return {ThermalStatusCode::FAILURE, status.toString8().c_str()};

    return {};
}

TemperatureType temperatureType(aidl::TemperatureType type)
{
    if (type < aidl::TemperatureType::UNKNOWN || type > aidl::TemperatureType::NPU)
        return TemperatureType::UNKNOWN;

    return static_cast<TemperatureType>(type);
}

V2_0::Temperature convert(const aidl::Temperature& t)
{
    return {temperatureType(t.type), android::String8(t.name).c_str(), t.value,
            static_cast<V2_0::ThrottlingSeverity>(t.throttlingStatus)};
}

class Callbacks : public aidl::BnThermalChangedCallback
{
  public:
    ThermalStatus add(const sp<Listener>& callback, bool filter, TemperatureType type)
    {
        if (!callback)
            return {ThermalStatusCode::FAILURE, "Missing callback"};

        std::lock_guard<std::mutex> lock(_mutex);

        for (const auto& entry : _entries)
        {
            if (android::hardware::interfacesEqual(entry.callback, callback))
                return {ThermalStatusCode::FAILURE, "Callback already registered"};
        }

        _entries.push_back({callback, filter, type});

        return {};
    }

    ThermalStatus remove(const sp<Listener>& callback)
    {
        std::lock_guard<std::mutex> lock(_mutex);

        for (auto it = _entries.begin(); it != _entries.end(); ++it)
        {
            if (!android::hardware::interfacesEqual(it->callback, callback))
                continue;

            _entries.erase(it);

            return {};
        }

        return {ThermalStatusCode::FAILURE, "Unknown callback"};
    }

    Status notifyThrottling(const aidl::Temperature& temperature) override
    {
        auto t = convert(temperature);
        std::vector<sp<Listener>> targets;
        {
            std::lock_guard<std::mutex> lock(_mutex);

            for (const auto& entry : _entries)
                if (!entry.filter || entry.type == t.type)
                    targets.push_back(entry.callback);
        }

        for (const auto& target : targets)
            if (!target->notifyThrottling(t).isOk())
                remove(target);

        return Status::ok();
    }

  private:
    struct Entry
    {
        sp<Listener> callback;
        bool filter;
        TemperatureType type;
    };

    std::mutex _mutex;
    std::vector<Entry> _entries;
};

class Thermal : public V2_0::IThermal
{
  public:
    Thermal(const sp<aidl::IThermal>& hal, const sp<Callbacks>& callbacks) : _hal(hal), _callbacks(callbacks) {}

    Return<void> getCurrentTemperatures(bool filter, TemperatureType type, getCurrentTemperatures_cb cb) override
    {
        std::vector<aidl::Temperature> values;
        auto status = _hal->getTemperatures(&values);
        std::vector<V2_0::Temperature> temperatures;

        for (const auto& t : values)
            if (!filter || temperatureType(t.type) == type)
                temperatures.push_back(convert(t));
        cb(result(status), temperatures);

        return Void();
    }

    Return<void> getTemperatureThresholds(bool filter, TemperatureType type, getTemperatureThresholds_cb cb) override
    {
        std::vector<aidl::TemperatureThreshold> values;
        auto status = _hal->getTemperatureThresholds(&values);
        std::vector<V2_0::TemperatureThreshold> thresholds;

        for (const auto& t : values)
        {
            if (filter && temperatureType(t.type) != type)
                continue;

            V2_0::TemperatureThreshold out{};
            out.type = temperatureType(t.type);
            out.name = android::String8(t.name).c_str();
            out.vrThrottlingThreshold = NAN;

            for (size_t i = 0; i <= static_cast<size_t>(V2_0::ThrottlingSeverity::SHUTDOWN); ++i)
            {
                out.hotThrottlingThresholds[i] =
                    i < t.hotThrottlingThresholds.size() ? t.hotThrottlingThresholds[i] : NAN;
                out.coldThrottlingThresholds[i] =
                    i < t.coldThrottlingThresholds.size() ? t.coldThrottlingThresholds[i] : NAN;
            }

            thresholds.push_back(out);
        }

        cb(result(status), thresholds);

        return Void();
    }

    Return<void> getCurrentCoolingDevices(bool filter, V2_0::CoolingType type, getCurrentCoolingDevices_cb cb) override
    {
        std::vector<aidl::CoolingDevice> values;
        auto status = _hal->getCoolingDevices(&values);
        std::vector<V2_0::CoolingDevice> devices;

        for (const auto& d : values)
        {
            auto kind = d.type >= aidl::CoolingType::FAN && d.type <= aidl::CoolingType::COMPONENT
                            ? static_cast<V2_0::CoolingType>(d.type)
                            : V2_0::CoolingType::COMPONENT;

            if (filter && kind != type)
                continue;

            devices.push_back({kind, android::String8(d.name).c_str(), static_cast<uint64_t>(d.value)});
        }

        cb(result(status), devices);

        return Void();
    }

    Return<void> registerThermalChangedCallback(const sp<Listener>& callback, bool filter, TemperatureType type,
                                                registerThermalChangedCallback_cb cb) override
    {
        cb(_callbacks->add(callback, filter, type));

        return Void();
    }

    Return<void> unregisterThermalChangedCallback(const sp<Listener>& callback,
                                                  unregisterThermalChangedCallback_cb cb) override
    {
        cb(_callbacks->remove(callback));

        return Void();
    }

    Return<void> getTemperatures(getTemperatures_cb cb) override
    {
        std::vector<aidl::Temperature> values;
        auto status = _hal->getTemperatures(&values);
        std::vector<V1_0::Temperature> temperatures;

        for (const auto& t : values)
        {
            if (t.type < aidl::TemperatureType::CPU || t.type > aidl::TemperatureType::SKIN)
                continue;

            temperatures.push_back(
                {static_cast<V1_0::TemperatureType>(t.type), android::String8(t.name).c_str(), t.value, NAN, NAN, NAN});
        }

        cb(result(status), temperatures);

        return Void();
    }

    Return<void> getCoolingDevices(getCoolingDevices_cb cb) override
    {
        std::vector<aidl::CoolingDevice> values;
        auto status = _hal->getCoolingDevices(&values);
        std::vector<V1_0::CoolingDevice> fans;

        for (const auto& d : values)
            if (d.type == aidl::CoolingType::FAN)
                fans.push_back(
                    {V1_0::CoolingType::FAN_RPM, android::String8(d.name).c_str(), static_cast<float>(d.value)});
        cb(result(status), fans);

        return Void();
    }

    Return<void> getCpuUsages(getCpuUsages_cb cb) override
    {
        cb({ThermalStatusCode::FAILURE, "CPU accounting unavailable from thermal HAL"}, {});

        return Void();
    }

  private:
    sp<aidl::IThermal> _hal;
    sp<Callbacks> _callbacks;
};

}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    sp<aidl::IThermal> hal = android::waitForVintfService<aidl::IThermal>();
    if (!hal)
        return 1;

    sp<shiba::DeathHandler> death = new shiba::DeathHandler();

    if (android::IInterface::asBinder(hal)->linkToDeath(death) != android::OK)
        return 1;

    sp<Callbacks> callbacks = new Callbacks();

    if (!hal->registerThermalChangedCallback(callbacks).isOk())
        return 1;

    sp<Thermal> service = new Thermal(hal, callbacks);
    if (service->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
