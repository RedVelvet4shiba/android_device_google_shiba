#include "Radio.h"

namespace shiba
{
namespace
{
using shiba::toAidl;
using shiba::toHidl;

V1_0::SendSmsResult toHidl(const messaging::SendSmsResult& in)
{
    V1_0::SendSmsResult out;
    out.messageRef = in.messageRef;
    out.ackPDU = in.ackPDU;
    out.errorCode = in.errorCode;

    return out;
}

V1_0::CdmaSmsMessage toHidl(const messaging::CdmaSmsMessage& in)
{
    V1_0::CdmaSmsMessage out;
    out.teleserviceId = in.teleserviceId;
    out.isServicePresent = in.isServicePresent;
    out.serviceCategory = in.serviceCategory;
    out.address.digitMode = static_cast<V1_0::CdmaSmsDigitMode>(in.address.digitMode);
    out.address.numberMode = in.address.isNumberModeDataNetwork ? V1_0::CdmaSmsNumberMode::DATA_NETWORK
                                                                : V1_0::CdmaSmsNumberMode::NOT_DATA_NETWORK;
    out.address.numberType = static_cast<V1_0::CdmaSmsNumberType>(in.address.numberType);
    out.address.numberPlan = static_cast<V1_0::CdmaSmsNumberPlan>(in.address.numberPlan);
    out.address.digits = castVec<uint8_t>(in.address.digits);
    out.subAddress.subaddressType = static_cast<V1_0::CdmaSmsSubaddressType>(in.subAddress.subaddressType);
    out.subAddress.odd = in.subAddress.odd;
    out.subAddress.digits = castVec<uint8_t>(in.subAddress.digits);
    out.bearerData = castVec<uint8_t>(in.bearerData);

    return out;
}

class MessagingResponse : public messaging::BnRadioMessagingResponse
{
  public:
    explicit MessagingResponse(Radio* radio) : _radio(radio) {}

    Status acknowledgeIncomingGsmSmsWithPduResponse(const hw::RadioResponseInfo& info) override
        RESPOND(acknowledgeIncomingGsmSmsWithPduResponse(toHidl(info)))
    Status acknowledgeLastIncomingCdmaSmsResponse(const hw::RadioResponseInfo& info) override
        RESPOND(acknowledgeLastIncomingCdmaSmsResponse(toHidl(info)))
    Status acknowledgeLastIncomingGsmSmsResponse(const hw::RadioResponseInfo& info) override
        RESPOND(acknowledgeLastIncomingGsmSmsResponse(toHidl(info)))
    Status acknowledgeRequest(int32_t serial) override RESPOND(acknowledgeRequest(serial))
    Status deleteSmsOnRuimResponse(const hw::RadioResponseInfo& info) override
        RESPOND(deleteSmsOnRuimResponse(toHidl(info)))
    Status deleteSmsOnSimResponse(const hw::RadioResponseInfo& info) override
        RESPOND(deleteSmsOnSimResponse(toHidl(info)))

    Status getCdmaBroadcastConfigResponse(const hw::RadioResponseInfo& info,
                                          const std::vector<messaging::CdmaBroadcastSmsConfigInfo>& configs) override
    {
        hidl_vec<V1_0::CdmaBroadcastSmsConfigInfo> out =
            mapVec<V1_0::CdmaBroadcastSmsConfigInfo>(configs, [](const messaging::CdmaBroadcastSmsConfigInfo& c)
            {
                V1_0::CdmaBroadcastSmsConfigInfo o;
                o.serviceCategory = c.serviceCategory;
                o.language = c.language;
                o.selected = c.selected;

                return o;
            });
        RESPOND(getCdmaBroadcastConfigResponse(toHidl(info), out))
    }

    Status getGsmBroadcastConfigResponse(const hw::RadioResponseInfo& info,
                                         const std::vector<messaging::GsmBroadcastSmsConfigInfo>& configs) override
    {
        hidl_vec<V1_0::GsmBroadcastSmsConfigInfo> out =
            mapVec<V1_0::GsmBroadcastSmsConfigInfo>(configs, [](const messaging::GsmBroadcastSmsConfigInfo& c)
            {
                V1_0::GsmBroadcastSmsConfigInfo o;
                o.fromServiceId = c.fromServiceId;
                o.toServiceId = c.toServiceId;
                o.fromCodeScheme = c.fromCodeScheme;
                o.toCodeScheme = c.toCodeScheme;
                o.selected = c.selected;

                return o;
            });
        RESPOND(getGsmBroadcastConfigResponse(toHidl(info), out))
    }

    Status getSmscAddressResponse(const hw::RadioResponseInfo& info, const std::string& smsc) override
        RESPOND(getSmscAddressResponse(toHidl(info), smsc))
    Status reportSmsMemoryStatusResponse(const hw::RadioResponseInfo& info) override
        RESPOND(reportSmsMemoryStatusResponse(toHidl(info)))
    Status sendCdmaSmsExpectMoreResponse(const hw::RadioResponseInfo& info,
                                         const messaging::SendSmsResult& sms) override
        RESPOND(sendCdmaSmsExpectMoreResponse(toHidl(info), toHidl(sms)))
    Status sendCdmaSmsResponse(const hw::RadioResponseInfo& info, const messaging::SendSmsResult& sms) override
        RESPOND(sendCdmaSmsResponse(toHidl(info), toHidl(sms)))
    Status sendImsSmsResponse(const hw::RadioResponseInfo& info, const messaging::SendSmsResult& sms) override
        RESPOND(sendImsSmsResponse(toHidl(info), toHidl(sms)))
    Status sendSmsExpectMoreResponse(const hw::RadioResponseInfo& info, const messaging::SendSmsResult& sms) override
        RESPOND(sendSMSExpectMoreResponse(toHidl(info), toHidl(sms)))
    Status sendSmsResponse(const hw::RadioResponseInfo& info, const messaging::SendSmsResult& sms) override
        RESPOND(sendSmsResponse(toHidl(info), toHidl(sms)))
    Status setCdmaBroadcastActivationResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCdmaBroadcastActivationResponse(toHidl(info)))
    Status setCdmaBroadcastConfigResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCdmaBroadcastConfigResponse(toHidl(info)))
    Status setGsmBroadcastActivationResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setGsmBroadcastActivationResponse(toHidl(info)))
    Status setGsmBroadcastConfigResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setGsmBroadcastConfigResponse(toHidl(info)))
    Status setSmscAddressResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setSmscAddressResponse(toHidl(info)))
    Status writeSmsToRuimResponse(const hw::RadioResponseInfo& info, int32_t index) override
        RESPOND(writeSmsToRuimResponse(toHidl(info), index))
    Status writeSmsToSimResponse(const hw::RadioResponseInfo& info, int32_t index) override
        RESPOND(writeSmsToSimResponse(toHidl(info), index))

  private:
    Radio* _radio;
};

class MessagingIndication : public messaging::BnRadioMessagingIndication
{
  public:
    explicit MessagingIndication(Radio* radio) : _radio(radio) {}

    Status cdmaNewSms(hw::RadioIndicationType type, const messaging::CdmaSmsMessage& msg) override
        INDICATE(cdmaNewSms(toHidl(type), toHidl(msg)))
    Status cdmaRuimSmsStorageFull(hw::RadioIndicationType type) override INDICATE(cdmaRuimSmsStorageFull(toHidl(type)))
    Status newBroadcastSms(hw::RadioIndicationType type, const std::vector<uint8_t>& data) override
        INDICATE(newBroadcastSms(toHidl(type), castVec<uint8_t>(data)))
    Status newSms(hw::RadioIndicationType type, const std::vector<uint8_t>& pdu) override
        INDICATE(newSms(toHidl(type), castVec<uint8_t>(pdu)))
    Status newSmsOnSim(hw::RadioIndicationType type, int32_t recordNumber) override
        INDICATE(newSmsOnSim(toHidl(type), recordNumber))
    Status newSmsStatusReport(hw::RadioIndicationType type, const std::vector<uint8_t>& pdu) override
        INDICATE(newSmsStatusReport(toHidl(type), castVec<uint8_t>(pdu)))
    Status simSmsStorageFull(hw::RadioIndicationType type) override INDICATE(simSmsStorageFull(toHidl(type)))

  private:
    Radio* _radio;
};
}

messaging::GsmSmsMessage toAidl(const V1_0::GsmSmsMessage& in)
{
    messaging::GsmSmsMessage out;
    out.smscPdu = in.smscPdu;
    out.pdu = in.pdu;

    return out;
}

messaging::CdmaSmsMessage toAidl(const V1_0::CdmaSmsMessage& in)
{
    messaging::CdmaSmsMessage out;
    out.teleserviceId = in.teleserviceId;
    out.isServicePresent = in.isServicePresent;
    out.serviceCategory = in.serviceCategory;
    out.address.digitMode = static_cast<int32_t>(in.address.digitMode);
    out.address.isNumberModeDataNetwork = in.address.numberMode == V1_0::CdmaSmsNumberMode::DATA_NETWORK;
    out.address.numberType = static_cast<int32_t>(in.address.numberType);
    out.address.numberPlan = static_cast<int32_t>(in.address.numberPlan);
    out.address.digits = castVec<uint8_t>(in.address.digits);
    out.subAddress.subaddressType = static_cast<int32_t>(in.subAddress.subaddressType);
    out.subAddress.odd = in.subAddress.odd;
    out.subAddress.digits = castVec<uint8_t>(in.subAddress.digits);
    out.bearerData = castVec<uint8_t>(in.bearerData);

    return out;
}

messaging::ImsSmsMessage toAidl(const V1_0::ImsSmsMessage& in)
{
    messaging::ImsSmsMessage out;
    out.tech = static_cast<hw::RadioTechnologyFamily>(in.tech);
    out.retry = in.retry;
    out.messageRef = in.messageRef;
    out.cdmaMessage =
        mapVec<messaging::CdmaSmsMessage>(in.cdmaMessage, [](const V1_0::CdmaSmsMessage& m) { return toAidl(m); });
    out.gsmMessage =
        mapVec<messaging::GsmSmsMessage>(in.gsmMessage, [](const V1_0::GsmSmsMessage& m) { return toAidl(m); });

    return out;
}

sp<messaging::IRadioMessagingResponse> makeMessagingResponse(Radio* radio)
{
    return new MessagingResponse(radio);
}

sp<messaging::IRadioMessagingIndication> makeMessagingIndication(Radio* radio)
{
    return new MessagingIndication(radio);
}
}
