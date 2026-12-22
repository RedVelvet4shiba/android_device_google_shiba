#include "Codec2.h"
#include "../include/DeathHandler.h"

#include <android/hardware/media/c2/IComponentInterface.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <codec2/hidl/1.1/ComponentStore.h>
#include <hidl/HidlTransportSupport.h>

#include <signal.h>

namespace shiba
{
namespace
{
class Reflector : public C2ParamReflector
{
    sp<aidl::IComponentStore> _store;

  public:
    explicit Reflector(const sp<aidl::IComponentStore>& store) : _store(store) {}

    std::unique_ptr<C2StructDescriptor> describe(C2Param::CoreIndex coreIndex) const override
    {
        std::vector<aidl::StructDescriptor> descriptors;
        std::unique_ptr<C2StructDescriptor> result;

        if (!_store->getStructDescriptors({static_cast<int32_t>(coreIndex.coreIndex())}, &descriptors).isOk() ||
            descriptors.empty())
            return nullptr;

        utils::objcpy(&result, toHidl(descriptors[0]));

        return result;
    }
};

class Store : public C2ComponentStore
{
    sp<aidl::IComponentStore> _store;
    std::unique_ptr<Configurable> _configurable;
    std::shared_ptr<Reflector> _reflector;

  public:
    explicit Store(const sp<aidl::IComponentStore>& store)
        : _store(store), _reflector(std::make_shared<Reflector>(store))
    {
        sp<aidl::IConfigurable> configurable;

        if (store->getConfigurable(&configurable).isOk() && configurable)
            _configurable = std::make_unique<Configurable>(configurable);
    }

    C2String getName() const override { return "default"; }

    c2_status_t createComponent(C2String name, std::shared_ptr<C2Component>* const component) override
    {
        c2_status_t status = C2_OK;
        *component = shiba::createComponent(_store, name, &status);

        return status;
    }

    c2_status_t createInterface(C2String name, std::shared_ptr<C2ComponentInterface>* const interface) override
    {
        sp<aidl::IComponentInterface> intf;
        c2_status_t status = toC2(_store->createInterface(name, &intf));
        if (status != C2_OK)
            return status;

        sp<aidl::IConfigurable> configurable;

        if (!intf || !intf->getConfigurable(&configurable).isOk() || !configurable)
            return C2_CORRUPTED;

        *interface = std::make_shared<Interface>(configurable);

        return C2_OK;
    }

    std::vector<std::shared_ptr<const C2Component::Traits>> listComponents() override
    {
        std::vector<aidl::IComponentStoreComponentTraits> traits;
        std::vector<std::shared_ptr<const C2Component::Traits>> result;

        if (!_store->listComponents(&traits).isOk())
            return result;

        for (const auto& in : traits)
        {
            hidl::IComponentStore::ComponentTraits converted;
            converted.name = in.name;
            converted.domain = static_cast<hidl::IComponentStore::ComponentTraits::Domain>(in.domain);
            converted.kind = static_cast<hidl::IComponentStore::ComponentTraits::Kind>(in.kind);
            converted.rank = static_cast<uint32_t>(in.rank);
            converted.mediaType = in.mediaType;
            converted.aliases.resize(in.aliases.size());

            for (size_t i = 0; i < in.aliases.size(); i++)
                converted.aliases[i] = in.aliases[i];

            auto c2 = std::make_shared<C2Component::Traits>();

            if (utils::objcpy(c2.get(), converted))
                result.push_back(c2);
        }

        return result;
    }

    c2_status_t copyBuffer(std::shared_ptr<C2GraphicBuffer>, std::shared_ptr<C2GraphicBuffer>) override
    {
        return C2_OMITTED;
    }

    c2_status_t query_sm(const std::vector<C2Param*>& stackParams, const std::vector<C2Param::Index>& heapIndices,
                         std::vector<std::unique_ptr<C2Param>>* const heapParams) const override
    {
        return _configurable ? _configurable->query(stackParams, heapIndices, C2_MAY_BLOCK, heapParams) : C2_OMITTED;
    }

    c2_status_t config_sm(const std::vector<C2Param*>& params,
                          std::vector<std::unique_ptr<C2SettingResult>>* const failures) override
    {
        return _configurable ? _configurable->config(params, C2_MAY_BLOCK, failures) : C2_OMITTED;
    }

    std::shared_ptr<C2ParamReflector> getParamReflector() const override { return _reflector; }

    c2_status_t querySupportedParams_nb(std::vector<std::shared_ptr<C2ParamDescriptor>>* const params) const override
    {
        return _configurable ? _configurable->querySupportedParams(params) : C2_OMITTED;
    }

    c2_status_t querySupportedValues_sm(std::vector<C2FieldSupportedValuesQuery>& fields) const override
    {
        return _configurable ? _configurable->querySupportedValues(fields, C2_MAY_BLOCK) : C2_OMITTED;
    }
};

}

std::shared_ptr<C2ComponentStore> createStore(const sp<aidl::IComponentStore>& store)
{
    return std::make_shared<Store>(store);
}
}

int main(int argc, char** argv)
{
    const char* instance = argc > 1 ? argv[1] : "default";
    signal(SIGPIPE, SIG_IGN);
    android::ProcessState::self()->setThreadPoolMaxThreadCount(8);
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(8, true);

    auto vendor = android::waitForVintfService<shiba::aidl::IComponentStore>(android::String16(instance));
    if (!vendor)
        return 1;

    android::sp<shiba::DeathHandler> death = new shiba::DeathHandler();

    if (android::IInterface::asBinder(vendor)->linkToDeath(death) != android::OK)
        return 1;

    android::sp<android::hardware::media::c2::V1_1::IComponentStore> store =
        new android::hardware::media::c2::V1_1::utils::ComponentStore(shiba::createStore(vendor));

    if (store->registerAsService(instance) != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
