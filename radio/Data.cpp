#include "Radio.h"

namespace shiba
{
namespace
{
using shiba::toAidl;
using shiba::toHidl;

V1_5::SetupDataCallResult toHidl(const data::SetupDataCallResult& in)
{
    V1_5::SetupDataCallResult out;
    out.cause = static_cast<V1_4::DataCallFailCause>(in.cause);
    out.suggestedRetryTime = static_cast<int32_t>(in.suggestedRetryTime);
    out.cid = in.cid;
    out.active = static_cast<V1_4::DataConnActiveStatus>(in.active);
    out.type = static_cast<V1_4::PdpProtocolType>(in.type);
    out.ifname = in.ifname;
    out.addresses = mapVec<V1_5::LinkAddress>(in.addresses, [](const data::LinkAddress& a)
    {
        V1_5::LinkAddress o;
        o.address = a.address;
        o.properties = a.addressProperties;
        o.deprecationTime = a.deprecationTime;
        o.expirationTime = a.expirationTime;

        return o;
    });

    out.dnses = toHidl(in.dnses);
    out.gateways = toHidl(in.gateways);
    out.pcscf = toHidl(in.pcscf);
    out.mtuV4 = in.mtuV4;
    out.mtuV6 = in.mtuV6;

    return out;
}

hidl_vec<V1_5::SetupDataCallResult> toHidl(const std::vector<data::SetupDataCallResult>& in)
{
    return mapVec<V1_5::SetupDataCallResult>(in, [](const data::SetupDataCallResult& r) { return toHidl(r); });
}

V1_1::KeepaliveStatus toHidl(const data::KeepaliveStatus& in)
{
    V1_1::KeepaliveStatus out;
    out.sessionHandle = in.sessionHandle;
    out.code = static_cast<V1_1::KeepaliveStatusCode>(in.code);

    return out;
}

class DataResponse : public data::BnRadioDataResponse
{
  public:
    explicit DataResponse(Radio* radio) : _radio(radio) {}

    Status acknowledgeRequest(int32_t serial) override RESPOND(acknowledgeRequest(serial))
    Status allocatePduSessionIdResponse(const hw::RadioResponseInfo&, int32_t) override { return Status::ok(); }
    Status cancelHandoverResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status deactivateDataCallResponse(const hw::RadioResponseInfo& info) override
        RESPOND(deactivateDataCallResponse(toHidl(info)))
    Status getDataCallListResponse(const hw::RadioResponseInfo& info,
                                   const std::vector<data::SetupDataCallResult>& dcResponse) override
        RESPOND(getDataCallListResponse_1_5(toHidl(info), toHidl(dcResponse)))
    Status getSlicingConfigResponse(const hw::RadioResponseInfo&, const data::SlicingConfig&) override
    {
        return Status::ok();
    }

    Status releasePduSessionIdResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status setDataAllowedResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setDataAllowedResponse(toHidl(info)))
    Status setDataProfileResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setDataProfileResponse_1_5(toHidl(info)))
    Status setDataThrottlingResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status setInitialAttachApnResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setInitialAttachApnResponse_1_5(toHidl(info)))
    Status setupDataCallResponse(const hw::RadioResponseInfo& info,
                                 const data::SetupDataCallResult& dcResponse) override
        RESPOND(setupDataCallResponse_1_5(toHidl(info), toHidl(dcResponse)))
    Status startHandoverResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status startKeepaliveResponse(const hw::RadioResponseInfo& info, const data::KeepaliveStatus& status) override
        RESPOND(startKeepaliveResponse(toHidl(info), toHidl(status)))
    Status stopKeepaliveResponse(const hw::RadioResponseInfo& info) override
        RESPOND(stopKeepaliveResponse(toHidl(info)))

  private:
    Radio* _radio;
};

class DataIndication : public data::BnRadioDataIndication
{
  public:
    explicit DataIndication(Radio* radio) : _radio(radio) {}

    Status dataCallListChanged(hw::RadioIndicationType type,
                               const std::vector<data::SetupDataCallResult>& dcList) override
        INDICATE(dataCallListChanged_1_5(toHidl(type), toHidl(dcList)))
    Status keepaliveStatus(hw::RadioIndicationType type, const data::KeepaliveStatus& status) override
        INDICATE(keepaliveStatus(toHidl(type), toHidl(status)))

    Status pcoData(hw::RadioIndicationType type, const data::PcoDataInfo& pco) override
    {
        V1_0::PcoDataInfo out;
        out.cid = pco.cid;
        out.bearerProto = pco.bearerProto;
        out.pcoId = pco.pcoId;
        out.contents = pco.contents;
        INDICATE(pcoData(toHidl(type), out))
    }

    Status unthrottleApn(hw::RadioIndicationType, const data::DataProfileInfo&) override { return Status::ok(); }
    Status slicingConfigChanged(hw::RadioIndicationType, const data::SlicingConfig&) override { return Status::ok(); }

  private:
    Radio* _radio;
};
}

data::DataProfileInfo toAidl(const V1_5::DataProfileInfo& in)
{
    data::DataProfileInfo out;
    out.profileId = static_cast<int32_t>(in.profileId);
    out.apn = in.apn;
    out.protocol = static_cast<data::PdpProtocolType>(in.protocol);
    out.roamingProtocol = static_cast<data::PdpProtocolType>(in.roamingProtocol);
    out.authType = static_cast<data::ApnAuthType>(in.authType);
    out.user = in.user;
    out.password = in.password;
    out.type = static_cast<int32_t>(in.type);
    out.maxConnsTime = in.maxConnsTime;
    out.maxConns = in.maxConns;
    out.waitTime = in.waitTime;
    out.enabled = in.enabled;
    out.supportedApnTypesBitmap = in.supportedApnTypesBitmap;
    out.bearerBitmap = in.bearerBitmap;
    out.mtuV4 = in.mtuV4;
    out.mtuV6 = in.mtuV6;
    out.preferred = in.preferred;
    out.persistent = in.persistent;
    out.alwaysOn = false;
    out.infrastructureBitmap = 1;

    return out;
}

data::LinkAddress toAidl(const V1_5::LinkAddress& in)
{
    data::LinkAddress out;
    out.address = in.address;
    out.addressProperties = in.properties;
    out.deprecationTime = in.deprecationTime;
    out.expirationTime = in.expirationTime;

    return out;
}

data::KeepaliveRequest toAidl(const V1_1::KeepaliveRequest& in)
{
    data::KeepaliveRequest out;
    out.type = static_cast<int32_t>(in.type);
    out.sourceAddress = castVec<uint8_t>(in.sourceAddress);
    out.sourcePort = in.sourcePort;
    out.destinationAddress = castVec<uint8_t>(in.destinationAddress);
    out.destinationPort = in.destinationPort;
    out.maxKeepaliveIntervalMillis = in.maxKeepaliveIntervalMillis;
    out.cid = in.cid;

    return out;
}

sp<data::IRadioDataResponse> makeDataResponse(Radio* radio)
{
    return new DataResponse(radio);
}

sp<data::IRadioDataIndication> makeDataIndication(Radio* radio)
{
    return new DataIndication(radio);
}
}
