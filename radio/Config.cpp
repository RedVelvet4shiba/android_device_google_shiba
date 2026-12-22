#include "Radio.h"

#include <android/hardware/radio/config/1.2/IRadioConfigIndication.h>
#include <android/hardware/radio/config/1.2/IRadioConfigResponse.h>
#include <android/hardware/radio/config/BnRadioConfigIndication.h>
#include <android/hardware/radio/config/BnRadioConfigResponse.h>
#include <android/hardware/radio/config/IRadioConfig.h>
#include <binder/IServiceManager.h>

namespace shiba
{
namespace
{
namespace config = android::hardware::radio::config;
namespace C1_0 = android::hardware::radio::config::V1_0;
namespace C1_1 = android::hardware::radio::config::V1_1;
namespace C1_2 = android::hardware::radio::config::V1_2;
using shiba::toHidl;

C1_2::SimSlotStatus toHidl(const config::SimSlotStatus& in)
{
    C1_2::SimSlotStatus out = {};
    out.base.cardState = static_cast<V1_0::CardState>(in.cardState);
    out.base.atr = in.atr;
    out.eid = in.eid;

    if (!in.portInfo.empty())
    {
        const config::SimPortInfo& port = in.portInfo[0];
        out.base.slotState = port.portActive ? C1_0::SlotState::ACTIVE : C1_0::SlotState::INACTIVE;
        out.base.logicalSlotId = port.logicalSlotId;
        out.base.iccid = port.iccId;
    }

    return out;
}

hidl_vec<C1_0::SimSlotStatus> toBase(const hidl_vec<C1_2::SimSlotStatus>& in)
{
    return mapVec<C1_0::SimSlotStatus>(std::vector<C1_2::SimSlotStatus>(in),
                                       [](const C1_2::SimSlotStatus& s) { return s.base; });
}

class Config : public C1_1::IRadioConfig
{
  public:
    Config();

    sp<C1_0::IRadioConfigResponse> response()
    {
        std::lock_guard<std::mutex> lock(_lock);

        return _response;
    }

    sp<C1_0::IRadioConfigIndication> indication()
    {
        std::lock_guard<std::mutex> lock(_lock);

        return _indication;
    }

    Return<void> setResponseFunctions(const sp<C1_0::IRadioConfigResponse>& response,
                                      const sp<C1_0::IRadioConfigIndication>& indication) override
    {
        std::lock_guard<std::mutex> lock(_lock);
        _response = response;
        _indication = indication;

        return Void();
    }

    Return<void> getSimSlotsStatus(int32_t serial) override
    {
        _config->getSimSlotsStatus(serial);

        return Void();
    }

    Return<void> setSimSlotsMapping(int32_t serial, const hidl_vec<uint32_t>& slotMap) override
    {
        std::vector<config::SlotPortMapping> mapping(slotMap.size());

        for (size_t i = 0; i < slotMap.size(); i++)
            mapping[i].physicalSlotId = slotMap[i];

        _config->setSimSlotsMapping(serial, mapping);

        return Void();
    }

    Return<void> getPhoneCapability(int32_t serial) override
    {
        _config->getPhoneCapability(serial);

        return Void();
    }

    Return<void> setPreferredDataModem(int32_t serial, uint8_t modemId) override
    {
        _config->setPreferredDataModem(serial, modemId);

        return Void();
    }

    Return<void> setModemsConfig(int32_t serial, const C1_1::ModemsConfig& modemsConfig) override
    {
        _config->setNumOfLiveModems(serial, modemsConfig.numOfLiveModems);

        return Void();
    }

    Return<void> getModemsConfig(int32_t serial) override
    {
        _config->getNumOfLiveModems(serial);

        return Void();
    }

  private:
    sp<config::IRadioConfig> _config;
    sp<C1_0::IRadioConfigResponse> _response;
    sp<C1_0::IRadioConfigIndication> _indication;
    std::mutex _lock;
};

class ConfigResponse : public config::BnRadioConfigResponse
{
  public:
    explicit ConfigResponse(Config* config) : _config(config) {}

    Status getHalDeviceCapabilitiesResponse(const hw::RadioResponseInfo&, bool) override { return Status::ok(); }

    Status getNumOfLiveModemsResponse(const hw::RadioResponseInfo& info, int8_t numOfLiveModems) override
    {
        sp<C1_1::IRadioConfigResponse> r = C1_1::IRadioConfigResponse::castFrom(_config->response());
        if (r != nullptr)
            r->getModemsConfigResponse(toHidl(info), {static_cast<uint8_t>(numOfLiveModems)}).isOk();

        return Status::ok();
    }

    Status getPhoneCapabilityResponse(const hw::RadioResponseInfo& info,
                                      const config::PhoneCapability& phoneCapability) override
    {
        C1_1::PhoneCapability out = {};
        out.maxActiveData = phoneCapability.maxActiveData;
        out.maxActiveInternetData = phoneCapability.maxActiveInternetData;
        out.isInternetLingeringSupported = phoneCapability.isInternetLingeringSupported;
        out.logicalModemList = mapVec<C1_1::ModemInfo>(
            phoneCapability.logicalModemIds, [](int8_t id) { return C1_1::ModemInfo{static_cast<uint8_t>(id)}; });

        sp<C1_1::IRadioConfigResponse> r = C1_1::IRadioConfigResponse::castFrom(_config->response());
        if (r != nullptr)
            r->getPhoneCapabilityResponse(toHidl(info), out).isOk();

        return Status::ok();
    }

    Status getSimSlotsStatusResponse(const hw::RadioResponseInfo& info,
                                     const std::vector<config::SimSlotStatus>& slotStatus) override
    {
        hidl_vec<C1_2::SimSlotStatus> out =
            mapVec<C1_2::SimSlotStatus>(slotStatus, [](const config::SimSlotStatus& s) { return toHidl(s); });

        sp<C1_0::IRadioConfigResponse> r = _config->response();
        sp<C1_2::IRadioConfigResponse> r12 = C1_2::IRadioConfigResponse::castFrom(r);
        if (r12 != nullptr)
            r12->getSimSlotsStatusResponse_1_2(toHidl(info), out).isOk();
        else if (r != nullptr)
            r->getSimSlotsStatusResponse(toHidl(info), toBase(out)).isOk();

        return Status::ok();
    }

    Status setNumOfLiveModemsResponse(const hw::RadioResponseInfo& info) override
    {
        sp<C1_1::IRadioConfigResponse> r = C1_1::IRadioConfigResponse::castFrom(_config->response());
        if (r != nullptr)
            r->setModemsConfigResponse(toHidl(info)).isOk();

        return Status::ok();
    }

    Status setPreferredDataModemResponse(const hw::RadioResponseInfo& info) override
    {
        sp<C1_1::IRadioConfigResponse> r = C1_1::IRadioConfigResponse::castFrom(_config->response());
        if (r != nullptr)
            r->setPreferredDataModemResponse(toHidl(info)).isOk();

        return Status::ok();
    }

    Status setSimSlotsMappingResponse(const hw::RadioResponseInfo& info) override
    {
        sp<C1_0::IRadioConfigResponse> r = _config->response();
        if (r != nullptr)
            r->setSimSlotsMappingResponse(toHidl(info)).isOk();

        return Status::ok();
    }

    Status getSimultaneousCallingSupportResponse(const hw::RadioResponseInfo&, const std::vector<int32_t>&) override
    {
        return Status::ok();
    }

  private:
    Config* _config;
};

class ConfigIndication : public config::BnRadioConfigIndication
{
  public:
    explicit ConfigIndication(Config* config) : _config(config) {}

    Status simSlotsStatusChanged(hw::RadioIndicationType type,
                                 const std::vector<config::SimSlotStatus>& slotStatus) override
    {
        hidl_vec<C1_2::SimSlotStatus> out =
            mapVec<C1_2::SimSlotStatus>(slotStatus, [](const config::SimSlotStatus& s) { return toHidl(s); });

        sp<C1_0::IRadioConfigIndication> i = _config->indication();
        sp<C1_2::IRadioConfigIndication> i12 = C1_2::IRadioConfigIndication::castFrom(i);
        if (i12 != nullptr)
            i12->simSlotsStatusChanged_1_2(toHidl(type), out).isOk();
        else if (i != nullptr)
            i->simSlotsStatusChanged(toHidl(type), toBase(out)).isOk();

        return Status::ok();
    }

    Status onSimultaneousCallingSupportChanged(const std::vector<int32_t>&) override { return Status::ok(); }

  private:
    Config* _config;
};

Config::Config()
{
    _config = android::waitForVintfService<config::IRadioConfig>();
    if (_config == nullptr)
        exit(1);

    _config->setResponseFunctions(new ConfigResponse(this), new ConfigIndication(this));
}
}

sp<C1_1::IRadioConfig> makeConfig()
{
    return new Config();
}
}
