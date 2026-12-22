#include "Radio.h"

namespace shiba
{
namespace
{
using shiba::toAidl;
using shiba::toHidl;

V1_0::IccIoResult toHidl(const sim::IccIoResult& in)
{
    V1_0::IccIoResult out;
    out.sw1 = in.sw1;
    out.sw2 = in.sw2;
    out.simResponse = in.simResponse;

    return out;
}

V1_5::CardStatus toHidl(const sim::CardStatus& in)
{
    V1_5::CardStatus out;
    V1_0::CardStatus& base = out.base.base.base;
    base.cardState = static_cast<V1_0::CardState>(in.cardState);
    base.universalPinState = static_cast<V1_0::PinState>(in.universalPinState);
    base.gsmUmtsSubscriptionAppIndex = in.gsmUmtsSubscriptionAppIndex;
    base.cdmaSubscriptionAppIndex = in.cdmaSubscriptionAppIndex;
    base.imsSubscriptionAppIndex = in.imsSubscriptionAppIndex;
    out.base.base.physicalSlotId = in.slotMap.physicalSlotId;
    out.base.base.atr = in.atr;
    out.base.base.iccid = in.iccid;
    out.base.eid = in.eid;
    out.applications = mapVec<V1_5::AppStatus>(in.applications, [](const sim::AppStatus& a)
    {
        V1_5::AppStatus o;
        o.base.appType = static_cast<V1_0::AppType>(a.appType);
        o.base.appState = static_cast<V1_0::AppState>(a.appState);
        o.base.persoSubstate = static_cast<V1_0::PersoSubstate>(a.persoSubstate);
        o.base.aidPtr = a.aidPtr;
        o.base.appLabelPtr = a.appLabelPtr;
        o.base.pin1Replaced = a.pin1Replaced;
        o.base.pin1 = static_cast<V1_0::PinState>(a.pin1);
        o.base.pin2 = static_cast<V1_0::PinState>(a.pin2);
        o.persoSubstate = static_cast<V1_5::PersoSubstate>(a.persoSubstate);

        return o;
    });

    base.applications = mapVec<V1_0::AppStatus>(out.applications, [](const V1_5::AppStatus& a) { return a.base; });

    return out;
}

std::string decodeImsi(const std::string& hex)
{
    std::string imsi;

    for (size_t i = 2; i + 1 < hex.size(); i += 2)
    {
        if (i > 2)
            imsi += hex[i + 1];

        imsi += hex[i];
    }
    while (!imsi.empty() && (imsi.back() == 'F' || imsi.back() == 'f'))
        imsi.pop_back();

    return imsi;
}

hidl_vec<V1_0::Carrier> toHidl(const std::vector<sim::Carrier>& in)
{
    return mapVec<V1_0::Carrier>(in, [](const sim::Carrier& c)
    {
        V1_0::Carrier o;
        o.mcc = c.mcc;
        o.mnc = c.mnc;
        o.matchType = static_cast<V1_0::CarrierMatchType>(c.matchType);
        o.matchData = c.matchData;

        return o;
    });
}

std::vector<sim::Carrier> toAidl(const hidl_vec<V1_0::Carrier>& in)
{
    return mapVec<sim::Carrier>(in, [](const V1_0::Carrier& c)
    {
        sim::Carrier o;
        o.mcc = c.mcc;
        o.mnc = c.mnc;
        o.matchType = static_cast<int32_t>(c.matchType);
        o.matchData = c.matchData;

        return o;
    });
}

class SimResponse : public sim::BnRadioSimResponse
{
  public:
    explicit SimResponse(Radio* radio) : _radio(radio) {}

    Status acknowledgeRequest(int32_t serial) override RESPOND(acknowledgeRequest(serial))
    Status areUiccApplicationsEnabledResponse(const hw::RadioResponseInfo& info, bool enabled) override
        RESPOND(areUiccApplicationsEnabledResponse(toHidl(info), enabled))
    Status changeIccPin2ForAppResponse(const hw::RadioResponseInfo& info, int32_t remainingRetries) override
        RESPOND(changeIccPin2ForAppResponse(toHidl(info), remainingRetries))
    Status changeIccPinForAppResponse(const hw::RadioResponseInfo& info, int32_t remainingRetries) override
        RESPOND(changeIccPinForAppResponse(toHidl(info), remainingRetries))
    Status enableUiccApplicationsResponse(const hw::RadioResponseInfo& info) override
        RESPOND(enableUiccApplicationsResponse(toHidl(info)))

    Status getAllowedCarriersResponse(const hw::RadioResponseInfo& info, const sim::CarrierRestrictions& carriers,
                                      sim::SimLockMultiSimPolicy multiSimPolicy) override
    {
        V1_4::CarrierRestrictionsWithPriority out;
        out.allowedCarriers = toHidl(carriers.allowedCarriers);
        out.excludedCarriers = toHidl(carriers.excludedCarriers);
        out.allowedCarriersPrioritized = carriers.allowedCarriersPrioritized;
        RESPOND(
            getAllowedCarriersResponse_1_4(toHidl(info), out, static_cast<V1_4::SimLockMultiSimPolicy>(multiSimPolicy)))
    }

    Status getCdmaSubscriptionResponse(const hw::RadioResponseInfo& info, const std::string& mdn,
                                       const std::string& hSid, const std::string& hNid, const std::string& min,
                                       const std::string& prl) override
        RESPOND(getCDMASubscriptionResponse(toHidl(info), mdn, hSid, hNid, min, prl))
    Status getCdmaSubscriptionSourceResponse(const hw::RadioResponseInfo& info,
                                             sim::CdmaSubscriptionSource source) override
        RESPOND(getCdmaSubscriptionSourceResponse(toHidl(info), static_cast<V1_0::CdmaSubscriptionSource>(source)))
    Status getFacilityLockForAppResponse(const hw::RadioResponseInfo& info, int32_t response) override
        RESPOND(getFacilityLockForAppResponse(toHidl(info), response))
    Status getIccCardStatusResponse(const hw::RadioResponseInfo& info, const sim::CardStatus& cardStatus) override
        RESPOND(getIccCardStatusResponse_1_5(toHidl(info), toHidl(cardStatus)))
    Status getImsiForAppResponse(const hw::RadioResponseInfo& info, const std::string& imsi) override
    {
        _radio->simIoDone();
        RESPOND(getIMSIForAppResponse(toHidl(info), imsi))
    }

    Status getSimPhonebookCapacityResponse(const hw::RadioResponseInfo&, const sim::PhonebookCapacity&) override
    {
        return Status::ok();
    }

    Status getSimPhonebookRecordsResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status iccCloseLogicalChannelResponse(const hw::RadioResponseInfo& info) override
        RESPOND(iccCloseLogicalChannelResponse(toHidl(info)))
    Status iccIoForAppResponse(const hw::RadioResponseInfo& info, const sim::IccIoResult& iccIo) override
    {
        _radio->simIoDone();

        if (_radio->takeImsiSerial(info.serial))
        {
            hw::RadioResponseInfo result = info;
            if (iccIo.sw1 != 0x90 && iccIo.sw1 != 0x91 && result.error == hw::RadioError::NONE)
                result.error = hw::RadioError::INTERNAL_ERR;

            RESPOND(getIMSIForAppResponse(toHidl(result),
                                          result.error == hw::RadioError::NONE ? decodeImsi(iccIo.simResponse) : ""))
        }

        RESPOND(iccIOForAppResponse(toHidl(info), toHidl(iccIo)))
    }

    Status iccOpenLogicalChannelResponse(const hw::RadioResponseInfo& info, int32_t channelId,
                                         const std::vector<uint8_t>& selectResponse) override
        RESPOND(iccOpenLogicalChannelResponse(toHidl(info), channelId, castVec<int8_t>(selectResponse)))
    Status iccTransmitApduBasicChannelResponse(const hw::RadioResponseInfo& info,
                                               const sim::IccIoResult& result) override
        RESPOND(iccTransmitApduBasicChannelResponse(toHidl(info), toHidl(result)))
    Status iccTransmitApduLogicalChannelResponse(const hw::RadioResponseInfo& info,
                                                 const sim::IccIoResult& result) override
        RESPOND(iccTransmitApduLogicalChannelResponse(toHidl(info), toHidl(result)))
    Status reportStkServiceIsRunningResponse(const hw::RadioResponseInfo& info) override
        RESPOND(reportStkServiceIsRunningResponse(toHidl(info)))
    Status requestIccSimAuthenticationResponse(const hw::RadioResponseInfo& info,
                                               const sim::IccIoResult& result) override
        RESPOND(requestIccSimAuthenticationResponse(toHidl(info), toHidl(result)))
    Status sendEnvelopeResponse(const hw::RadioResponseInfo& info, const std::string& commandResponse) override
        RESPOND(sendEnvelopeResponse(toHidl(info), commandResponse))
    Status sendEnvelopeWithStatusResponse(const hw::RadioResponseInfo& info, const sim::IccIoResult& iccIo) override
        RESPOND(sendEnvelopeWithStatusResponse(toHidl(info), toHidl(iccIo)))
    Status sendTerminalResponseToSimResponse(const hw::RadioResponseInfo& info) override
        RESPOND(sendTerminalResponseToSimResponse(toHidl(info)))
    Status setAllowedCarriersResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setAllowedCarriersResponse_1_4(toHidl(info)))
    Status setCarrierInfoForImsiEncryptionResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCarrierInfoForImsiEncryptionResponse(toHidl(info)))
    Status setCdmaSubscriptionSourceResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCdmaSubscriptionSourceResponse(toHidl(info)))
    Status setFacilityLockForAppResponse(const hw::RadioResponseInfo& info, int32_t retry) override
        RESPOND(setFacilityLockForAppResponse(toHidl(info), retry))
    Status setSimCardPowerResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setSimCardPowerResponse_1_1(toHidl(info)))
    Status setUiccSubscriptionResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setUiccSubscriptionResponse(toHidl(info)))
    Status supplyIccPin2ForAppResponse(const hw::RadioResponseInfo& info, int32_t remainingRetries) override
        RESPOND(supplyIccPin2ForAppResponse(toHidl(info), remainingRetries))
    Status supplyIccPinForAppResponse(const hw::RadioResponseInfo& info, int32_t remainingRetries) override
        RESPOND(supplyIccPinForAppResponse(toHidl(info), remainingRetries))
    Status supplyIccPuk2ForAppResponse(const hw::RadioResponseInfo& info, int32_t remainingRetries) override
        RESPOND(supplyIccPuk2ForAppResponse(toHidl(info), remainingRetries))
    Status supplyIccPukForAppResponse(const hw::RadioResponseInfo& info, int32_t remainingRetries) override
        RESPOND(supplyIccPukForAppResponse(toHidl(info), remainingRetries))
    Status supplySimDepersonalizationResponse(const hw::RadioResponseInfo& info, sim::PersoSubstate persoType,
                                              int32_t remainingRetries) override
        RESPOND(supplySimDepersonalizationResponse(toHidl(info), static_cast<V1_5::PersoSubstate>(persoType),
                                                   remainingRetries))
    Status updateSimPhonebookRecordsResponse(const hw::RadioResponseInfo&, int32_t) override { return Status::ok(); }
    Status iccCloseLogicalChannelWithSessionInfoResponse(const hw::RadioResponseInfo& info) override
        RESPOND(iccCloseLogicalChannelResponse(toHidl(info)))

  private:
    Radio* _radio;
};

class SimIndication : public sim::BnRadioSimIndication
{
  public:
    explicit SimIndication(Radio* radio) : _radio(radio) {}

    Status carrierInfoForImsiEncryption(hw::RadioIndicationType type) override
        INDICATE(carrierInfoForImsiEncryption(toHidl(type)))
    Status cdmaSubscriptionSourceChanged(hw::RadioIndicationType type, sim::CdmaSubscriptionSource cdmaSource) override
        INDICATE(cdmaSubscriptionSourceChanged(toHidl(type), static_cast<V1_0::CdmaSubscriptionSource>(cdmaSource)))
    Status simPhonebookChanged(hw::RadioIndicationType) override { return Status::ok(); }
    Status simPhonebookRecordsReceived(hw::RadioIndicationType, sim::PbReceivedStatus,
                                       const std::vector<sim::PhonebookRecordInfo>&) override
    {
        return Status::ok();
    }

    Status simRefresh(hw::RadioIndicationType type, const sim::SimRefreshResult& refreshResult) override
    {
        V1_0::SimRefreshResult out;
        out.type = static_cast<V1_0::SimRefreshType>(refreshResult.type);
        out.efId = refreshResult.efId;
        out.aid = refreshResult.aid;
        INDICATE(simRefresh(toHidl(type), out))
    }

    Status simStatusChanged(hw::RadioIndicationType type) override INDICATE(simStatusChanged(toHidl(type)))
    Status stkEventNotify(hw::RadioIndicationType type, const std::string& cmd) override
        INDICATE(stkEventNotify(toHidl(type), cmd))
    Status stkProactiveCommand(hw::RadioIndicationType type, const std::string& cmd) override
        INDICATE(stkProactiveCommand(toHidl(type), cmd))
    Status stkSessionEnd(hw::RadioIndicationType type) override INDICATE(stkSessionEnd(toHidl(type)))
    Status subscriptionStatusChanged(hw::RadioIndicationType type, bool activate) override
        INDICATE(subscriptionStatusChanged(toHidl(type), activate))
    Status uiccApplicationsEnablementChanged(hw::RadioIndicationType type, bool enabled) override
        INDICATE(uiccApplicationsEnablementChanged(toHidl(type), enabled))

  private:
    Radio* _radio;
};
}

sim::IccIo toAidl(const V1_0::IccIo& in)
{
    sim::IccIo out;
    out.command = in.command;
    out.fileId = in.fileId;
    out.path = in.path;
    out.p1 = in.p1;
    out.p2 = in.p2;
    out.p3 = in.p3;
    out.data = in.data;
    out.pin2 = in.pin2;
    out.aid = in.aid;

    return out;
}

sim::SimApdu toAidl(const V1_0::SimApdu& in)
{
    sim::SimApdu out;
    out.sessionId = in.sessionId;
    out.cla = in.cla;
    out.instruction = in.instruction;
    out.p1 = in.p1;
    out.p2 = in.p2;
    out.p3 = in.p3;
    out.data = in.data;

    return out;
}

sim::CarrierRestrictions toAidl(const V1_4::CarrierRestrictionsWithPriority& in)
{
    sim::CarrierRestrictions out;
    out.allowedCarriers = toAidl(in.allowedCarriers);
    out.excludedCarriers = toAidl(in.excludedCarriers);
    out.allowedCarriersPrioritized = in.allowedCarriersPrioritized;

    return out;
}

sp<sim::IRadioSimResponse> makeSimResponse(Radio* radio)
{
    return new SimResponse(radio);
}

sp<sim::IRadioSimIndication> makeSimIndication(Radio* radio)
{
    return new SimIndication(radio);
}
}
