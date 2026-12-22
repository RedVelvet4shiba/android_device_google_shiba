#include "Radio.h"

namespace shiba
{
namespace
{
using shiba::toAidl;
using shiba::toHidl;

hidl_vec<V1_0::HardwareConfig> toHidl(const std::vector<modem::HardwareConfig>& in)
{
    return mapVec<V1_0::HardwareConfig>(in, [](const modem::HardwareConfig& c)
    {
        V1_0::HardwareConfig out;
        out.type = static_cast<V1_0::HardwareConfigType>(c.type);
        out.uuid = c.uuid;
        out.state = static_cast<V1_0::HardwareConfigState>(c.state);
        out.modem = mapVec<V1_0::HardwareConfigModem>(c.modem, [](const modem::HardwareConfigModem& m)
        {
            V1_0::HardwareConfigModem o;
            o.rilModel = m.rilModel;
            o.rat = static_cast<uint32_t>(m.rat);
            o.maxVoice = m.maxVoiceCalls;
            o.maxData = m.maxDataCalls;
            o.maxStandby = m.maxStandby;

            return o;
        });

        out.sim = mapVec<V1_0::HardwareConfigSim>(c.sim, [](const modem::HardwareConfigSim& m)
        {
            V1_0::HardwareConfigSim o;
            o.modemUuid = m.modemUuid;

            return o;
        });

        return out;
    });
}

class ModemResponse : public modem::BnRadioModemResponse
{
  public:
    explicit ModemResponse(Radio* radio) : _radio(radio) {}

    Status acknowledgeRequest(int32_t serial) override RESPOND(acknowledgeRequest(serial))
    Status enableModemResponse(const hw::RadioResponseInfo& info) override RESPOND(enableModemResponse(toHidl(info)))
    Status getBasebandVersionResponse(const hw::RadioResponseInfo& info, const std::string& version) override
        RESPOND(getBasebandVersionResponse(toHidl(info), version))
    Status getDeviceIdentityResponse(const hw::RadioResponseInfo& info, const std::string& imei,
                                     const std::string& imeisv, const std::string& esn,
                                     const std::string& meid) override
        RESPOND(getDeviceIdentityResponse(toHidl(info), imei, imeisv, esn, meid))
    Status getHardwareConfigResponse(const hw::RadioResponseInfo& info,
                                     const std::vector<modem::HardwareConfig>& config) override
        RESPOND(getHardwareConfigResponse(toHidl(info), toHidl(config)))

    Status getModemActivityInfoResponse(const hw::RadioResponseInfo& info,
                                        const modem::ActivityStatsInfo& activityInfo) override
    {
        V1_0::ActivityStatsInfo out = {};
        out.sleepModeTimeMs = activityInfo.sleepModeTimeMs;
        out.idleModeTimeMs = activityInfo.idleModeTimeMs;

        for (const modem::ActivityStatsTechSpecificInfo& tech : activityInfo.techSpecificInfo)
        {
            for (size_t i = 0; i < tech.txmModetimeMs.size() && i < 5; i++)
                out.txmModetimeMs[i] += tech.txmModetimeMs[i];

            out.rxModeTimeMs += tech.rxModeTimeMs;
        }

        RESPOND(getModemActivityInfoResponse(toHidl(info), out))
    }

    Status getModemStackStatusResponse(const hw::RadioResponseInfo& info, bool isEnabled) override
        RESPOND(getModemStackStatusResponse(toHidl(info), isEnabled))
    Status getRadioCapabilityResponse(const hw::RadioResponseInfo& info, const modem::RadioCapability& rc) override
        RESPOND(getRadioCapabilityResponse(toHidl(info), toHidl(rc)))
    Status nvReadItemResponse(const hw::RadioResponseInfo& info, const std::string& result) override
        RESPOND(nvReadItemResponse(toHidl(info), result))
    Status nvResetConfigResponse(const hw::RadioResponseInfo& info) override
        RESPOND(nvResetConfigResponse(toHidl(info)))
    Status nvWriteCdmaPrlResponse(const hw::RadioResponseInfo& info) override
        RESPOND(nvWriteCdmaPrlResponse(toHidl(info)))
    Status nvWriteItemResponse(const hw::RadioResponseInfo& info) override RESPOND(nvWriteItemResponse(toHidl(info)))
    Status requestShutdownResponse(const hw::RadioResponseInfo& info) override
        RESPOND(requestShutdownResponse(toHidl(info)))
    Status sendDeviceStateResponse(const hw::RadioResponseInfo& info) override
        RESPOND(sendDeviceStateResponse(toHidl(info)))
    Status setRadioCapabilityResponse(const hw::RadioResponseInfo& info, const modem::RadioCapability& rc) override
        RESPOND(setRadioCapabilityResponse(toHidl(info), toHidl(rc)))
    Status setRadioPowerResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setRadioPowerResponse_1_5(toHidl(info)))
    Status getImeiResponse(const hw::RadioResponseInfo&, const std::unique_ptr<modem::ImeiInfo>&) override
    {
        return Status::ok();
    }

  private:
    Radio* _radio;
};

class ModemIndication : public modem::BnRadioModemIndication
{
  public:
    explicit ModemIndication(Radio* radio) : _radio(radio) {}

    Status hardwareConfigChanged(hw::RadioIndicationType type,
                                 const std::vector<modem::HardwareConfig>& configs) override
        INDICATE(hardwareConfigChanged(toHidl(type), toHidl(configs)))
    Status modemReset(hw::RadioIndicationType type, const std::string& reason) override
        INDICATE(modemReset(toHidl(type), reason))
    Status radioCapabilityIndication(hw::RadioIndicationType type, const modem::RadioCapability& rc) override
        INDICATE(radioCapabilityIndication(toHidl(type), toHidl(rc)))
    Status radioStateChanged(hw::RadioIndicationType type, modem::RadioState radioState) override
        INDICATE(radioStateChanged(toHidl(type), static_cast<V1_0::RadioState>(radioState)))
    Status rilConnected(hw::RadioIndicationType type) override INDICATE(rilConnected(toHidl(type)))
    Status onImeiMappingChanged(hw::RadioIndicationType, const modem::ImeiInfo&) override { return Status::ok(); }

  private:
    Radio* _radio;
};
}

modem::RadioCapability toAidl(const V1_0::RadioCapability& in)
{
    modem::RadioCapability out;
    out.session = in.session;
    out.phase = static_cast<int32_t>(in.phase);
    out.raf = static_cast<int32_t>(in.raf);
    out.logicalModemUuid = in.logicalModemUuid;
    out.status = static_cast<int32_t>(in.status);

    return out;
}

V1_0::RadioCapability toHidl(const modem::RadioCapability& in)
{
    V1_0::RadioCapability out;
    out.session = in.session;
    out.phase = static_cast<V1_0::RadioCapabilityPhase>(in.phase);
    out.raf = in.raf;
    out.logicalModemUuid = in.logicalModemUuid;
    out.status = static_cast<V1_0::RadioCapabilityStatus>(in.status);

    return out;
}

sp<modem::IRadioModemResponse> makeModemResponse(Radio* radio)
{
    return new ModemResponse(radio);
}

sp<modem::IRadioModemIndication> makeModemIndication(Radio* radio)
{
    return new ModemIndication(radio);
}
}
