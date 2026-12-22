#include "Radio.h"

namespace shiba
{
namespace
{
using shiba::toAidl;
using shiba::toHidl;

hidl_vec<V1_0::UusInfo> toHidl(const std::vector<voice::UusInfo>& in)
{
    return mapVec<V1_0::UusInfo>(in, [](const voice::UusInfo& u)
    {
        V1_0::UusInfo o;
        o.uusType = static_cast<V1_0::UusType>(u.uusType);
        o.uusDcs = static_cast<V1_0::UusDcs>(u.uusDcs);
        o.uusData = u.uusData;

        return o;
    });
}

V1_0::CallForwardInfo toHidl(const voice::CallForwardInfo& in)
{
    V1_0::CallForwardInfo out;
    out.status = static_cast<V1_0::CallForwardInfoStatus>(in.status);
    out.reason = in.reason;
    out.serviceClass = in.serviceClass;
    out.toa = in.toa;
    out.number = in.number;
    out.timeSeconds = in.timeSeconds;

    return out;
}

V1_0::CdmaSignalInfoRecord toHidl(const voice::CdmaSignalInfoRecord& in)
{
    V1_0::CdmaSignalInfoRecord out;
    out.isPresent = in.isPresent;
    out.signalType = in.signalType;
    out.alertPitch = in.alertPitch;
    out.signal = in.signal;

    return out;
}

class VoiceResponse : public voice::BnRadioVoiceResponse
{
  public:
    explicit VoiceResponse(Radio* radio) : _radio(radio) {}

    Status acceptCallResponse(const hw::RadioResponseInfo& info) override RESPOND(acceptCallResponse(toHidl(info)))
    Status acknowledgeRequest(int32_t serial) override RESPOND(acknowledgeRequest(serial))
    Status cancelPendingUssdResponse(const hw::RadioResponseInfo& info) override
        RESPOND(cancelPendingUssdResponse(toHidl(info)))
    Status conferenceResponse(const hw::RadioResponseInfo& info) override RESPOND(conferenceResponse(toHidl(info)))
    Status dialResponse(const hw::RadioResponseInfo& info) override RESPOND(dialResponse(toHidl(info)))
    Status emergencyDialResponse(const hw::RadioResponseInfo& info) override
        RESPOND(emergencyDialResponse(toHidl(info)))
    Status exitEmergencyCallbackModeResponse(const hw::RadioResponseInfo& info) override
        RESPOND(exitEmergencyCallbackModeResponse(toHidl(info)))
    Status explicitCallTransferResponse(const hw::RadioResponseInfo& info) override
        RESPOND(explicitCallTransferResponse(toHidl(info)))
    Status getCallForwardStatusResponse(const hw::RadioResponseInfo& info,
                                        const std::vector<voice::CallForwardInfo>& callForwardInfos) override
        RESPOND(getCallForwardStatusResponse(
            toHidl(info),
            mapVec<V1_0::CallForwardInfo>(callForwardInfos, [](const voice::CallForwardInfo& c) { return toHidl(c); })))
    Status getCallWaitingResponse(const hw::RadioResponseInfo& info, bool enable, int32_t serviceClass) override
        RESPOND(getCallWaitingResponse(toHidl(info), enable, serviceClass))
    Status getClipResponse(const hw::RadioResponseInfo& info, voice::ClipStatus status) override
        RESPOND(getClipResponse(toHidl(info), static_cast<V1_0::ClipStatus>(status)))
    Status getClirResponse(const hw::RadioResponseInfo& info, int32_t n, int32_t m) override
        RESPOND(getClirResponse(toHidl(info), n, m))

    Status getCurrentCallsResponse(const hw::RadioResponseInfo& info, const std::vector<voice::Call>& calls) override
    {
        hidl_vec<V1_2::Call> out = mapVec<V1_2::Call>(calls, [](const voice::Call& c)
        {
            V1_2::Call o;
            o.base.state = static_cast<V1_0::CallState>(c.state);
            o.base.index = c.index;
            o.base.toa = c.toa;
            o.base.isMpty = c.isMpty;
            o.base.isMT = c.isMT;
            o.base.als = c.als;
            o.base.isVoice = c.isVoice;
            o.base.isVoicePrivacy = c.isVoicePrivacy;
            o.base.number = c.number;
            o.base.numberPresentation = static_cast<V1_0::CallPresentation>(c.numberPresentation);
            o.base.name = c.name;
            o.base.namePresentation = static_cast<V1_0::CallPresentation>(c.namePresentation);
            o.base.uusInfo = toHidl(c.uusInfo);
            o.audioQuality = static_cast<V1_2::AudioQuality>(c.audioQuality);

            return o;
        });

        RESPOND(getCurrentCallsResponse_1_2(toHidl(info), out))
    }

    Status getLastCallFailCauseResponse(const hw::RadioResponseInfo& info,
                                        const voice::LastCallFailCauseInfo& failCauseinfo) override
    {
        V1_0::LastCallFailCauseInfo out;
        out.causeCode = static_cast<V1_0::LastCallFailCause>(failCauseinfo.causeCode);
        out.vendorCause = failCauseinfo.vendorCause;
        RESPOND(getLastCallFailCauseResponse(toHidl(info), out))
    }

    Status getMuteResponse(const hw::RadioResponseInfo& info, bool enable) override
        RESPOND(getMuteResponse(toHidl(info), enable))
    Status getPreferredVoicePrivacyResponse(const hw::RadioResponseInfo& info, bool enable) override
        RESPOND(getPreferredVoicePrivacyResponse(toHidl(info), enable))
    Status getTtyModeResponse(const hw::RadioResponseInfo& info, voice::TtyMode mode) override
        RESPOND(getTTYModeResponse(toHidl(info), static_cast<V1_0::TtyMode>(mode)))
    Status handleStkCallSetupRequestFromSimResponse(const hw::RadioResponseInfo& info) override
        RESPOND(handleStkCallSetupRequestFromSimResponse(toHidl(info)))
    Status hangupConnectionResponse(const hw::RadioResponseInfo& info) override
        RESPOND(hangupConnectionResponse(toHidl(info)))
    Status hangupForegroundResumeBackgroundResponse(const hw::RadioResponseInfo& info) override
        RESPOND(hangupForegroundResumeBackgroundResponse(toHidl(info)))
    Status hangupWaitingOrBackgroundResponse(const hw::RadioResponseInfo& info) override
        RESPOND(hangupWaitingOrBackgroundResponse(toHidl(info)))
    Status isVoNrEnabledResponse(const hw::RadioResponseInfo&, bool) override { return Status::ok(); }
    Status rejectCallResponse(const hw::RadioResponseInfo& info) override RESPOND(rejectCallResponse(toHidl(info)))
    Status sendBurstDtmfResponse(const hw::RadioResponseInfo& info) override
        RESPOND(sendBurstDtmfResponse(toHidl(info)))
    Status sendCdmaFeatureCodeResponse(const hw::RadioResponseInfo& info) override
        RESPOND(sendCDMAFeatureCodeResponse(toHidl(info)))
    Status sendDtmfResponse(const hw::RadioResponseInfo& info) override RESPOND(sendDtmfResponse(toHidl(info)))
    Status sendUssdResponse(const hw::RadioResponseInfo& info) override RESPOND(sendUssdResponse(toHidl(info)))
    Status separateConnectionResponse(const hw::RadioResponseInfo& info) override
        RESPOND(separateConnectionResponse(toHidl(info)))
    Status setCallForwardResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCallForwardResponse(toHidl(info)))
    Status setCallWaitingResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCallWaitingResponse(toHidl(info)))
    Status setClirResponse(const hw::RadioResponseInfo& info) override RESPOND(setClirResponse(toHidl(info)))
    Status setMuteResponse(const hw::RadioResponseInfo& info) override RESPOND(setMuteResponse(toHidl(info)))
    Status setPreferredVoicePrivacyResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setPreferredVoicePrivacyResponse(toHidl(info)))
    Status setTtyModeResponse(const hw::RadioResponseInfo& info) override RESPOND(setTTYModeResponse(toHidl(info)))
    Status setVoNrEnabledResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status startDtmfResponse(const hw::RadioResponseInfo& info) override RESPOND(startDtmfResponse(toHidl(info)))
    Status stopDtmfResponse(const hw::RadioResponseInfo& info) override RESPOND(stopDtmfResponse(toHidl(info)))
    Status switchWaitingOrHoldingAndActiveResponse(const hw::RadioResponseInfo& info) override
        RESPOND(switchWaitingOrHoldingAndActiveResponse(toHidl(info)))

  private:
    Radio* _radio;
};

class VoiceIndication : public voice::BnRadioVoiceIndication
{
  public:
    explicit VoiceIndication(Radio* radio) : _radio(radio) {}

    Status callRing(hw::RadioIndicationType type, bool isGsm, const voice::CdmaSignalInfoRecord& record) override
        INDICATE(callRing(toHidl(type), isGsm, toHidl(record)))
    Status callStateChanged(hw::RadioIndicationType type) override INDICATE(callStateChanged(toHidl(type)))

    Status cdmaCallWaiting(hw::RadioIndicationType type, const voice::CdmaCallWaiting& callWaitingRecord) override
    {
        V1_0::CdmaCallWaiting out;
        out.number = callWaitingRecord.number;
        out.numberPresentation =
            static_cast<V1_0::CdmaCallWaitingNumberPresentation>(callWaitingRecord.numberPresentation);
        out.name = callWaitingRecord.name;
        out.signalInfoRecord = toHidl(callWaitingRecord.signalInfoRecord);
        out.numberType = static_cast<V1_0::CdmaCallWaitingNumberType>(callWaitingRecord.numberType);
        out.numberPlan = static_cast<V1_0::CdmaCallWaitingNumberPlan>(callWaitingRecord.numberPlan);
        INDICATE(cdmaCallWaiting(toHidl(type), out))
    }

    Status cdmaInfoRec(hw::RadioIndicationType, const std::vector<voice::CdmaInformationRecord>&) override
    {
        return Status::ok();
    }

    Status cdmaOtaProvisionStatus(hw::RadioIndicationType type, voice::CdmaOtaProvisionStatus status) override
        INDICATE(cdmaOtaProvisionStatus(toHidl(type), static_cast<V1_0::CdmaOtaProvisionStatus>(status)))

    Status currentEmergencyNumberList(hw::RadioIndicationType type,
                                      const std::vector<voice::EmergencyNumber>& emergencyNumberList) override
    {
        hidl_vec<V1_4::EmergencyNumber> out =
            mapVec<V1_4::EmergencyNumber>(emergencyNumberList, [](const voice::EmergencyNumber& e)
            {
                V1_4::EmergencyNumber o;
                o.number = e.number;
                o.mcc = e.mcc;
                o.mnc = e.mnc;
                o.categories = e.categories;
                o.urns = toHidl(e.urns);
                o.sources = e.sources;

                return o;
            });
        INDICATE(currentEmergencyNumberList(toHidl(type), out))
    }

    Status enterEmergencyCallbackMode(hw::RadioIndicationType type) override
        INDICATE(enterEmergencyCallbackMode(toHidl(type)))
    Status exitEmergencyCallbackMode(hw::RadioIndicationType type) override
        INDICATE(exitEmergencyCallbackMode(toHidl(type)))
    Status indicateRingbackTone(hw::RadioIndicationType type, bool start) override
        INDICATE(indicateRingbackTone(toHidl(type), start))

    Status onSupplementaryServiceIndication(hw::RadioIndicationType type, const voice::StkCcUnsolSsResult& ss) override
    {
        V1_0::StkCcUnsolSsResult out;
        out.serviceType = static_cast<V1_0::SsServiceType>(ss.serviceType);
        out.requestType = static_cast<V1_0::SsRequestType>(ss.requestType);
        out.teleserviceType = static_cast<V1_0::SsTeleserviceType>(ss.teleserviceType);
        out.serviceClass = ss.serviceClass;
        out.result = static_cast<V1_0::RadioError>(ss.result);
        out.ssInfo = mapVec<V1_0::SsInfoData>(ss.ssInfo, [](const voice::SsInfoData& d)
        {
            V1_0::SsInfoData o;
            o.ssInfo = d.ssInfo;

            return o;
        });

        out.cfData = mapVec<V1_0::CfData>(ss.cfData, [](const voice::CfData& d)
        {
            V1_0::CfData o;
            o.cfInfo =
                mapVec<V1_0::CallForwardInfo>(d.cfInfo, [](const voice::CallForwardInfo& c) { return toHidl(c); });

            return o;
        });

        INDICATE(onSupplementaryServiceIndication(toHidl(type), out))
    }

    Status onUssd(hw::RadioIndicationType type, voice::UssdModeType modeType, const std::string& msg) override
        INDICATE(onUssd(toHidl(type), static_cast<V1_0::UssdModeType>(modeType), msg))
    Status resendIncallMute(hw::RadioIndicationType type) override INDICATE(resendIncallMute(toHidl(type)))
    Status srvccStateNotify(hw::RadioIndicationType type, voice::SrvccState state) override
        INDICATE(srvccStateNotify(toHidl(type), static_cast<V1_0::SrvccState>(state)))
    Status stkCallControlAlphaNotify(hw::RadioIndicationType type, const std::string& alpha) override
        INDICATE(stkCallControlAlphaNotify(toHidl(type), alpha))
    Status stkCallSetup(hw::RadioIndicationType type, int64_t timeout) override
        INDICATE(stkCallSetup(toHidl(type), timeout))

  private:
    Radio* _radio;
};
}

voice::Dial toAidl(const V1_0::Dial& in)
{
    voice::Dial out;
    out.address = in.address;
    out.clir = static_cast<int32_t>(in.clir);
    out.uusInfo = mapVec<voice::UusInfo>(in.uusInfo, [](const V1_0::UusInfo& u)
    {
        voice::UusInfo o;
        o.uusType = static_cast<int32_t>(u.uusType);
        o.uusDcs = static_cast<int32_t>(u.uusDcs);
        o.uusData = u.uusData;

        return o;
    });

    return out;
}

voice::CallForwardInfo toAidl(const V1_0::CallForwardInfo& in)
{
    voice::CallForwardInfo out;
    out.status = static_cast<int32_t>(in.status);
    out.reason = in.reason;
    out.serviceClass = in.serviceClass;
    out.toa = in.toa;
    out.number = in.number;
    out.timeSeconds = in.timeSeconds;

    return out;
}

sp<voice::IRadioVoiceResponse> makeVoiceResponse(Radio* radio)
{
    return new VoiceResponse(radio);
}

sp<voice::IRadioVoiceIndication> makeVoiceIndication(Radio* radio)
{
    return new VoiceIndication(radio);
}
}
