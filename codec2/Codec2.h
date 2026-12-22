#pragma once

#include <android/hardware/media/c2/1.0/types.h>
#include <android/hardware/media/c2/IComponent.h>
#include <android/hardware/media/c2/IComponentStore.h>
#include <android/hardware/media/c2/IConfigurable.h>
#include <codec2/hidl/1.0/types.h>
#include <C2Component.h>

#include <memory>
#include <vector>

namespace shiba
{
using android::sp;
using android::hardware::hidl_vec;

namespace aidl = android::hardware::media::c2;
namespace hidl = android::hardware::media::c2::V1_0;
namespace utils = android::hardware::media::c2::V1_0::utils;

inline c2_status_t toC2(const android::binder::Status& status)
{
    if (status.isOk())
        return C2_OK;

    if (status.exceptionCode() == android::binder::Status::EX_SERVICE_SPECIFIC)
        return static_cast<c2_status_t>(status.serviceSpecificErrorCode());

    return C2_CORRUPTED;
}

inline hidl_vec<uint8_t> toHidl(const std::vector<uint8_t>& bytes)
{
    return hidl_vec<uint8_t>(bytes);
}

inline std::vector<uint8_t> toAidl(const hidl_vec<uint8_t>& bytes)
{
    return std::vector<uint8_t>(bytes.begin(), bytes.end());
}

hidl::ParamDescriptor toHidl(const aidl::ParamDescriptor& in);
hidl::SettingResult toHidl(const aidl::SettingResult& in);
hidl::StructDescriptor toHidl(const aidl::StructDescriptor& in);
hidl::FieldSupportedValuesQueryResult toHidl(const aidl::FieldSupportedValuesQueryResult& in);
aidl::FieldSupportedValuesQuery toAidl(const hidl::FieldSupportedValuesQuery& in);

class Configurable
{
    sp<aidl::IConfigurable> _base;

  public:
    explicit Configurable(const sp<aidl::IConfigurable>& base) : _base(base) {}

    c2_status_t query(const std::vector<C2Param*>& stackParams, const std::vector<C2Param::Index>& heapIndices,
                      c2_blocking_t mayBlock, std::vector<std::unique_ptr<C2Param>>* heapParams) const;

    c2_status_t config(const std::vector<C2Param*>& params, c2_blocking_t mayBlock,
                       std::vector<std::unique_ptr<C2SettingResult>>* failures);

    c2_status_t querySupportedParams(std::vector<std::shared_ptr<C2ParamDescriptor>>* params) const;
    c2_status_t querySupportedValues(std::vector<C2FieldSupportedValuesQuery>& fields, c2_blocking_t mayBlock) const;
};

class Interface : public C2ComponentInterface
{
    Configurable _configurable;
    C2String _name;
    c2_node_id_t _id;

  public:
    explicit Interface(const sp<aidl::IConfigurable>& base);

    C2String getName() const override { return _name; }
    c2_node_id_t getId() const override { return _id; }
    c2_status_t query_vb(const std::vector<C2Param*>& stackParams, const std::vector<C2Param::Index>& heapIndices,
                         c2_blocking_t mayBlock, std::vector<std::unique_ptr<C2Param>>* const heapParams) const override
    {
        return _configurable.query(stackParams, heapIndices, mayBlock, heapParams);
    }

    c2_status_t config_vb(const std::vector<C2Param*>& params, c2_blocking_t mayBlock,
                          std::vector<std::unique_ptr<C2SettingResult>>* const failures) override
    {
        return _configurable.config(params, mayBlock, failures);
    }

    c2_status_t createTunnel_sm(c2_node_id_t) override { return C2_OMITTED; }
    c2_status_t releaseTunnel_sm(c2_node_id_t) override { return C2_OMITTED; }
    c2_status_t querySupportedParams_nb(std::vector<std::shared_ptr<C2ParamDescriptor>>* const params) const override
    {
        return _configurable.querySupportedParams(params);
    }

    c2_status_t querySupportedValues_vb(std::vector<C2FieldSupportedValuesQuery>& fields,
                                        c2_blocking_t mayBlock) const override
    {
        return _configurable.querySupportedValues(fields, mayBlock);
    }
};

std::shared_ptr<C2ComponentStore> createStore(const sp<aidl::IComponentStore>& store);
std::shared_ptr<C2Component> createComponent(const sp<aidl::IComponentStore>& store, const std::string& name,
                                             c2_status_t* status);
}
