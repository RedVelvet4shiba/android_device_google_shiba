#include "Radio.h"

#include <utils/SystemClock.h>

namespace shiba
{
namespace
{
using shiba::toAidl;
using shiba::toHidl;

V1_2::CellIdentityOperatorNames toHidl(const network::OperatorInfo& in)
{
    V1_2::CellIdentityOperatorNames out;
    out.alphaLong = in.alphaLong;
    out.alphaShort = in.alphaShort;

    return out;
}

V1_5::OptionalCsgInfo toHidl(const std::unique_ptr<network::ClosedSubscriberGroupInfo>& in)
{
    V1_5::OptionalCsgInfo out;

    if (in == nullptr)
        return out;

    V1_5::ClosedSubscriberGroupInfo csg;
    csg.csgIndication = in->csgIndication;
    csg.homeNodebName = in->homeNodebName;
    csg.csgIdentity = in->csgIdentity;
    out.csgInfo(csg);

    return out;
}

V1_5::CellIdentityGsm toHidl(const network::CellIdentityGsm& in)
{
    V1_5::CellIdentityGsm out;
    out.base.base.mcc = in.mcc;
    out.base.base.mnc = in.mnc;
    out.base.base.lac = in.lac;
    out.base.base.cid = in.cid;
    out.base.base.arfcn = in.arfcn;
    out.base.base.bsic = in.bsic;
    out.base.operatorNames = toHidl(in.operatorNames);
    out.additionalPlmns = toHidl(in.additionalPlmns);

    return out;
}

V1_5::CellIdentityWcdma toHidl(const network::CellIdentityWcdma& in)
{
    V1_5::CellIdentityWcdma out;
    out.base.base.mcc = in.mcc;
    out.base.base.mnc = in.mnc;
    out.base.base.lac = in.lac;
    out.base.base.cid = in.cid;
    out.base.base.psc = in.psc;
    out.base.base.uarfcn = in.uarfcn;
    out.base.operatorNames = toHidl(in.operatorNames);
    out.additionalPlmns = toHidl(in.additionalPlmns);
    out.optionalCsgInfo = toHidl(in.csgInfo);

    return out;
}

V1_5::CellIdentityTdscdma toHidl(const network::CellIdentityTdscdma& in)
{
    V1_5::CellIdentityTdscdma out;
    out.base.base.mcc = in.mcc;
    out.base.base.mnc = in.mnc;
    out.base.base.lac = in.lac;
    out.base.base.cid = in.cid;
    out.base.base.cpid = in.cpid;
    out.base.uarfcn = in.uarfcn;
    out.base.operatorNames = toHidl(in.operatorNames);
    out.additionalPlmns = toHidl(in.additionalPlmns);
    out.optionalCsgInfo = toHidl(in.csgInfo);

    return out;
}

V1_2::CellIdentityCdma toHidl(const network::CellIdentityCdma& in)
{
    V1_2::CellIdentityCdma out;
    out.base.networkId = in.networkId;
    out.base.systemId = in.systemId;
    out.base.baseStationId = in.baseStationId;
    out.base.longitude = in.longitude;
    out.base.latitude = in.latitude;
    out.operatorNames = toHidl(in.operatorNames);

    return out;
}

V1_5::CellIdentityLte toHidl(const network::CellIdentityLte& in)
{
    V1_5::CellIdentityLte out;
    out.base.base.mcc = in.mcc;
    out.base.base.mnc = in.mnc;
    out.base.base.ci = in.ci;
    out.base.base.pci = in.pci;
    out.base.base.tac = in.tac;
    out.base.base.earfcn = in.earfcn;
    out.base.operatorNames = toHidl(in.operatorNames);
    out.base.bandwidth = in.bandwidth;
    out.additionalPlmns = toHidl(in.additionalPlmns);
    out.optionalCsgInfo = toHidl(in.csgInfo);
    out.bands = castVec<V1_5::EutranBands>(in.bands);

    return out;
}

V1_5::CellIdentityNr toHidl(const network::CellIdentityNr& in)
{
    V1_5::CellIdentityNr out;
    out.base.mcc = in.mcc;
    out.base.mnc = in.mnc;
    out.base.nci = in.nci;
    out.base.pci = in.pci;
    out.base.tac = in.tac;
    out.base.nrarfcn = in.nrarfcn;
    out.base.operatorNames = toHidl(in.operatorNames);
    out.additionalPlmns = toHidl(in.additionalPlmns);
    out.bands = castVec<V1_5::NgranBands>(in.bands);

    return out;
}

V1_5::CellIdentity toHidl(const network::CellIdentity& in)
{
    V1_5::CellIdentity out;

    switch (in.tag)
    {
        case network::CellIdentity::gsm: out.gsm(toHidl(in.gsmId)); break;
        case network::CellIdentity::wcdma: out.wcdma(toHidl(in.wcdmaId)); break;
        case network::CellIdentity::tdscdma: out.tdscdma(toHidl(in.tdscdmaId)); break;
        case network::CellIdentity::cdma: out.cdma(toHidl(in.cdmaId)); break;
        case network::CellIdentity::lte: out.lte(toHidl(in.lteId)); break;
        case network::CellIdentity::nr: out.nr(toHidl(in.nrId)); break;
    }

    return out;
}

V1_0::GsmSignalStrength toHidl(const network::GsmSignalStrength& in)
{
    V1_0::GsmSignalStrength out;
    out.signalStrength = in.signalStrength;
    out.bitErrorRate = in.bitErrorRate;
    out.timingAdvance = in.timingAdvance;

    return out;
}

V1_2::WcdmaSignalStrength toHidl(const network::WcdmaSignalStrength& in)
{
    V1_2::WcdmaSignalStrength out;
    out.base.signalStrength = in.signalStrength;
    out.base.bitErrorRate = in.bitErrorRate;
    out.rscp = in.rscp;
    out.ecno = in.ecno;

    return out;
}

V1_2::TdscdmaSignalStrength toHidl(const network::TdscdmaSignalStrength& in)
{
    V1_2::TdscdmaSignalStrength out;
    out.signalStrength = in.signalStrength;
    out.bitErrorRate = in.bitErrorRate;
    out.rscp = in.rscp;

    return out;
}

V1_0::LteSignalStrength toHidl(const network::LteSignalStrength& in)
{
    V1_0::LteSignalStrength out;
    out.signalStrength = in.signalStrength;
    out.rsrp = in.rsrp;
    out.rsrq = in.rsrq;
    out.rssnr = in.rssnr;
    out.cqi = in.cqi;
    out.timingAdvance = in.timingAdvance;

    return out;
}

V1_4::NrSignalStrength toHidl(const network::NrSignalStrength& in)
{
    V1_4::NrSignalStrength out;
    out.ssRsrp = in.ssRsrp;
    out.ssRsrq = in.ssRsrq;
    out.ssSinr = in.ssSinr;
    out.csiRsrp = in.csiRsrp;
    out.csiRsrq = in.csiRsrq;
    out.csiSinr = in.csiSinr;

    return out;
}

V1_0::CdmaSignalStrength toHidl(const network::CdmaSignalStrength& in)
{
    V1_0::CdmaSignalStrength out;
    out.dbm = in.dbm;
    out.ecio = in.ecio;

    return out;
}

V1_0::EvdoSignalStrength toHidl(const network::EvdoSignalStrength& in)
{
    V1_0::EvdoSignalStrength out;
    out.dbm = in.dbm;
    out.ecio = in.ecio;
    out.signalNoiseRatio = in.signalNoiseRatio;

    return out;
}

V1_4::SignalStrength toHidl(const network::SignalStrength& in)
{
    V1_4::SignalStrength out;
    out.gsm = toHidl(in.gsm);
    out.cdma = toHidl(in.cdma);
    out.evdo = toHidl(in.evdo);
    out.lte = toHidl(in.lte);
    out.tdscdma = toHidl(in.tdscdma);
    out.wcdma = toHidl(in.wcdma);
    out.nr = toHidl(in.nr);

    return out;
}

V1_5::CellInfo toHidl(const network::CellInfo& in)
{
    V1_5::CellInfo out;
    out.registered = in.registered;
    out.timeStampType = V1_0::TimeStampType::OEM_RIL;
    out.timeStamp = android::elapsedRealtimeNano();
    out.connectionStatus = static_cast<V1_2::CellConnectionStatus>(in.connectionStatus);

    const network::CellInfoRatSpecificInfo& rat = in.ratSpecificInfo;

    switch (rat.tag)
    {
        case network::CellInfoRatSpecificInfo::gsm:
        {
            V1_5::CellInfoGsm o;
            o.cellIdentityGsm = toHidl(rat.gsmInfo.cellIdentityGsm);
            o.signalStrengthGsm = toHidl(rat.gsmInfo.signalStrengthGsm);
            out.ratSpecificInfo.gsm(o);
            break;
        }
        case network::CellInfoRatSpecificInfo::wcdma:
        {
            V1_5::CellInfoWcdma o;
            o.cellIdentityWcdma = toHidl(rat.wcdmaInfo.cellIdentityWcdma);
            o.signalStrengthWcdma = toHidl(rat.wcdmaInfo.signalStrengthWcdma);
            out.ratSpecificInfo.wcdma(o);
            break;
        }
        case network::CellInfoRatSpecificInfo::tdscdma:
        {
            V1_5::CellInfoTdscdma o;
            o.cellIdentityTdscdma = toHidl(rat.tdscdmaInfo.cellIdentityTdscdma);
            o.signalStrengthTdscdma = toHidl(rat.tdscdmaInfo.signalStrengthTdscdma);
            out.ratSpecificInfo.tdscdma(o);
            break;
        }
        case network::CellInfoRatSpecificInfo::lte:
        {
            V1_5::CellInfoLte o;
            o.cellIdentityLte = toHidl(rat.lteInfo.cellIdentityLte);
            o.signalStrengthLte = toHidl(rat.lteInfo.signalStrengthLte);
            out.ratSpecificInfo.lte(o);
            break;
        }
        case network::CellInfoRatSpecificInfo::nr:
        {
            V1_5::CellInfoNr o;
            o.cellIdentityNr = toHidl(rat.nrInfo.cellIdentityNr);
            o.signalStrengthNr = toHidl(rat.nrInfo.signalStrengthNr);
            out.ratSpecificInfo.nr(o);
            break;
        }
        case network::CellInfoRatSpecificInfo::cdma:
        {
            V1_2::CellInfoCdma o;
            o.cellIdentityCdma = toHidl(rat.cdmaInfo.cellIdentityCdma);
            o.signalStrengthCdma = toHidl(rat.cdmaInfo.signalStrengthCdma);
            o.signalStrengthEvdo = toHidl(rat.cdmaInfo.signalStrengthEvdo);
            out.ratSpecificInfo.cdma(o);
            break;
        }
    }

    return out;
}

hidl_vec<V1_5::CellInfo> toHidl(const std::vector<network::CellInfo>& in)
{
    return mapVec<V1_5::CellInfo>(in, [](const network::CellInfo& c) { return toHidl(c); });
}

V1_5::RegStateResult toHidl(const network::RegStateResult& in)
{
    V1_5::RegStateResult out;
    out.regState = static_cast<V1_0::RegState>(in.regState);
    out.rat = static_cast<V1_4::RadioTechnology>(in.rat);
    out.reasonForDenial = static_cast<V1_5::RegistrationFailCause>(in.reasonForDenial);
    out.cellIdentity = toHidl(in.cellIdentity);
    out.registeredPlmn = in.registeredPlmn;

    const network::AccessTechnologySpecificInfo& info = in.accessTechnologySpecificInfo;
    if (info.tag == network::AccessTechnologySpecificInfo::cdmaInfo)
    {
        V1_5::RegStateResult::AccessTechnologySpecificInfo::Cdma2000RegistrationInfo cdma;
        cdma.cssSupported = info.cdma.cssSupported;
        cdma.roamingIndicator = info.cdma.roamingIndicator;
        cdma.systemIsInPrl = static_cast<V1_5::PrlIndicator>(info.cdma.systemIsInPrl);
        cdma.defaultRoamingIndicator = info.cdma.defaultRoamingIndicator;
        out.accessTechnologySpecificInfo.cdmaInfo(cdma);
    }
    else if (info.tag == network::AccessTechnologySpecificInfo::eutranInfo)
    {
        V1_5::RegStateResult::AccessTechnologySpecificInfo::EutranRegistrationInfo eutran;
        eutran.lteVopsInfo.isVopsSupported = info.eutran.lteVopsInfo.isVopsSupported;
        eutran.lteVopsInfo.isEmcBearerSupported = info.eutran.lteVopsInfo.isEmcBearerSupported;
        eutran.nrIndicators.isEndcAvailable = info.eutran.nrIndicators.isEndcAvailable;
        eutran.nrIndicators.isDcNrRestricted = info.eutran.nrIndicators.isDcNrRestricted;
        eutran.nrIndicators.isNrAvailable = info.eutran.nrIndicators.isNrAvailable;
        out.accessTechnologySpecificInfo.eutranInfo(eutran);
    }

    return out;
}

hidl_vec<V1_5::BarringInfo> toHidl(const std::vector<network::BarringInfo>& in)
{
    return mapVec<V1_5::BarringInfo>(in, [](const network::BarringInfo& b)
    {
        V1_5::BarringInfo o;
        o.serviceType = static_cast<V1_5::BarringInfo::ServiceType>(b.serviceType);
        o.barringType = static_cast<V1_5::BarringInfo::BarringType>(b.barringType);

        if (b.barringTypeSpecificInfo != nullptr)
        {
            V1_5::BarringInfo::BarringTypeSpecificInfo::Conditional conditional;
            conditional.factor = b.barringTypeSpecificInfo->factor;
            conditional.timeSeconds = b.barringTypeSpecificInfo->timeSeconds;
            conditional.isBarred = b.barringTypeSpecificInfo->isBarred;
            o.barringTypeSpecificInfo.conditional(conditional);
        }

        return o;
    });
}

hw::AccessNetwork toAidlRan(V1_5::RadioAccessNetworks in)
{
    switch (in)
    {
        case V1_5::RadioAccessNetworks::GERAN: return hw::AccessNetwork::GERAN;
        case V1_5::RadioAccessNetworks::UTRAN: return hw::AccessNetwork::UTRAN;
        case V1_5::RadioAccessNetworks::EUTRAN: return hw::AccessNetwork::EUTRAN;
        case V1_5::RadioAccessNetworks::NGRAN: return hw::AccessNetwork::NGRAN;
        case V1_5::RadioAccessNetworks::CDMA2000: return hw::AccessNetwork::CDMA2000;
        default: return hw::AccessNetwork::UNKNOWN;
    }
}

class NetworkResponse : public network::BnRadioNetworkResponse
{
  public:
    explicit NetworkResponse(Radio* radio) : _radio(radio) {}

    Status acknowledgeRequest(int32_t serial) override RESPOND(acknowledgeRequest(serial))
    Status getAllowedNetworkTypesBitmapResponse(const hw::RadioResponseInfo& info, int32_t networkTypeBitmap) override
        RESPOND(getPreferredNetworkTypeBitmapResponse(toHidl(info), networkTypeBitmap))
    Status getAvailableBandModesResponse(const hw::RadioResponseInfo& info,
                                         const std::vector<network::RadioBandMode>& bandModes) override
        RESPOND(getAvailableBandModesResponse(toHidl(info), castVec<V1_0::RadioBandMode>(bandModes)))

    Status getAvailableNetworksResponse(const hw::RadioResponseInfo& info,
                                        const std::vector<network::OperatorInfo>& networkInfos) override
    {
        hidl_vec<V1_0::OperatorInfo> out = mapVec<V1_0::OperatorInfo>(networkInfos, [](const network::OperatorInfo& o)
        {
            V1_0::OperatorInfo r;
            r.alphaLong = o.alphaLong;
            r.alphaShort = o.alphaShort;
            r.operatorNumeric = o.operatorNumeric;
            r.status = static_cast<V1_0::OperatorStatus>(o.status);

            return r;
        });

        RESPOND(getAvailableNetworksResponse(toHidl(info), out))
    }

    Status getBarringInfoResponse(const hw::RadioResponseInfo& info, const network::CellIdentity& cellIdentity,
                                  const std::vector<network::BarringInfo>& barringInfos) override
        RESPOND(getBarringInfoResponse(toHidl(info), toHidl(cellIdentity), toHidl(barringInfos)))
    Status getCdmaRoamingPreferenceResponse(const hw::RadioResponseInfo& info, network::CdmaRoamingType type) override
        RESPOND(getCdmaRoamingPreferenceResponse(toHidl(info), static_cast<V1_0::CdmaRoamingType>(type)))
    Status getCellInfoListResponse(const hw::RadioResponseInfo& info,
                                   const std::vector<network::CellInfo>& cellInfo) override
        RESPOND(getCellInfoListResponse_1_5(toHidl(info), toHidl(cellInfo)))
    Status getDataRegistrationStateResponse(const hw::RadioResponseInfo& info,
                                            const network::RegStateResult& dataRegResponse) override
        RESPOND(getDataRegistrationStateResponse_1_5(toHidl(info), toHidl(dataRegResponse)))
    Status getImsRegistrationStateResponse(const hw::RadioResponseInfo& info, bool isRegistered,
                                           hw::RadioTechnologyFamily ratFamily) override
        RESPOND(getImsRegistrationStateResponse(toHidl(info), isRegistered,
                                                static_cast<V1_0::RadioTechnologyFamily>(ratFamily)))
    Status getNetworkSelectionModeResponse(const hw::RadioResponseInfo& info, bool manual) override
        RESPOND(getNetworkSelectionModeResponse(toHidl(info), manual))
    Status getOperatorResponse(const hw::RadioResponseInfo& info, const std::string& longName,
                               const std::string& shortName, const std::string& numeric) override
        RESPOND(getOperatorResponse(toHidl(info), longName, shortName, numeric))
    Status getSignalStrengthResponse(const hw::RadioResponseInfo& info,
                                     const network::SignalStrength& signalStrength) override
        RESPOND(getSignalStrengthResponse_1_4(toHidl(info), toHidl(signalStrength)))
    Status getSystemSelectionChannelsResponse(const hw::RadioResponseInfo&,
                                              const std::vector<network::RadioAccessSpecifier>&) override
    {
        return Status::ok();
    }

    Status getVoiceRadioTechnologyResponse(const hw::RadioResponseInfo& info, hw::RadioTechnology rat) override
        RESPOND(getVoiceRadioTechnologyResponse(toHidl(info), static_cast<V1_0::RadioTechnology>(rat)))
    Status getVoiceRegistrationStateResponse(const hw::RadioResponseInfo& info,
                                             const network::RegStateResult& voiceRegResponse) override
        RESPOND(getVoiceRegistrationStateResponse_1_5(toHidl(info), toHidl(voiceRegResponse)))
    Status isNrDualConnectivityEnabledResponse(const hw::RadioResponseInfo&, bool) override { return Status::ok(); }
    Status setAllowedNetworkTypesBitmapResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setPreferredNetworkTypeBitmapResponse(toHidl(info)))
    Status setBandModeResponse(const hw::RadioResponseInfo& info) override RESPOND(setBandModeResponse(toHidl(info)))
    Status setBarringPasswordResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setBarringPasswordResponse(toHidl(info)))
    Status setCdmaRoamingPreferenceResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCdmaRoamingPreferenceResponse(toHidl(info)))
    Status setCellInfoListRateResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setCellInfoListRateResponse(toHidl(info)))
    Status setIndicationFilterResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setIndicationFilterResponse_1_5(toHidl(info)))
    Status setLinkCapacityReportingCriteriaResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setLinkCapacityReportingCriteriaResponse_1_5(toHidl(info)))
    Status setLocationUpdatesResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setLocationUpdatesResponse(toHidl(info)))
    Status setNetworkSelectionModeAutomaticResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setNetworkSelectionModeAutomaticResponse(toHidl(info)))
    Status setNetworkSelectionModeManualResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setNetworkSelectionModeManualResponse_1_5(toHidl(info)))
    Status setNrDualConnectivityStateResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status setSignalStrengthReportingCriteriaResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setSignalStrengthReportingCriteriaResponse_1_5(toHidl(info)))
    Status setSuppServiceNotificationsResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setSuppServiceNotificationsResponse(toHidl(info)))
    Status setSystemSelectionChannelsResponse(const hw::RadioResponseInfo& info) override
        RESPOND(setSystemSelectionChannelsResponse_1_5(toHidl(info)))
    Status startNetworkScanResponse(const hw::RadioResponseInfo& info) override
        RESPOND(startNetworkScanResponse_1_5(toHidl(info)))
    Status stopNetworkScanResponse(const hw::RadioResponseInfo& info) override
        RESPOND(stopNetworkScanResponse(toHidl(info)))
    Status supplyNetworkDepersonalizationResponse(const hw::RadioResponseInfo& info, int32_t remainingRetries) override
        RESPOND(supplyNetworkDepersonalizationResponse(toHidl(info), remainingRetries))
    Status setUsageSettingResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status getUsageSettingResponse(const hw::RadioResponseInfo&, network::UsageSetting) override
    {
        return Status::ok();
    }

    Status setEmergencyModeResponse(const hw::RadioResponseInfo&, const network::EmergencyRegResult&) override
    {
        return Status::ok();
    }

    Status triggerEmergencyNetworkScanResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status exitEmergencyModeResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status cancelEmergencyNetworkScanResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status setNullCipherAndIntegrityEnabledResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status isNullCipherAndIntegrityEnabledResponse(const hw::RadioResponseInfo&, bool) override { return Status::ok(); }
    Status isN1ModeEnabledResponse(const hw::RadioResponseInfo&, bool) override { return Status::ok(); }
    Status setN1ModeEnabledResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status isCellularIdentifierTransparencyEnabledResponse(const hw::RadioResponseInfo&, bool) override
    {
        return Status::ok();
    }

    Status setCellularIdentifierTransparencyEnabledResponse(const hw::RadioResponseInfo&) override
    {
        return Status::ok();
    }

    Status setSecurityAlgorithmsUpdatedEnabledResponse(const hw::RadioResponseInfo&) override { return Status::ok(); }
    Status isSecurityAlgorithmsUpdatedEnabledResponse(const hw::RadioResponseInfo&, bool) override
    {
        return Status::ok();
    }

  private:
    Radio* _radio;
};

class NetworkIndication : public network::BnRadioNetworkIndication
{
  public:
    explicit NetworkIndication(Radio* radio) : _radio(radio) {}

    Status barringInfoChanged(hw::RadioIndicationType type, const network::CellIdentity& cellIdentity,
                              const std::vector<network::BarringInfo>& barringInfos) override
        INDICATE(barringInfoChanged(toHidl(type), toHidl(cellIdentity), toHidl(barringInfos)))
    Status cdmaPrlChanged(hw::RadioIndicationType type, int32_t version) override
        INDICATE(cdmaPrlChanged(toHidl(type), version))
    Status cellInfoList(hw::RadioIndicationType type, const std::vector<network::CellInfo>& records) override
        INDICATE(cellInfoList_1_5(toHidl(type), toHidl(records)))

    Status currentLinkCapacityEstimate(hw::RadioIndicationType type, const network::LinkCapacityEstimate& lce) override
    {
        V1_2::LinkCapacityEstimate out;
        out.downlinkCapacityKbps = lce.downlinkCapacityKbps;
        out.uplinkCapacityKbps = lce.uplinkCapacityKbps;
        INDICATE(currentLinkCapacityEstimate(toHidl(type), out))
    }

    Status currentPhysicalChannelConfigs(hw::RadioIndicationType type,
                                         const std::vector<network::PhysicalChannelConfig>& configs) override
    {
        hidl_vec<V1_4::PhysicalChannelConfig> out =
            mapVec<V1_4::PhysicalChannelConfig>(configs, [](const network::PhysicalChannelConfig& c)
            {
                V1_4::PhysicalChannelConfig o;
                o.base.status = static_cast<V1_2::CellConnectionStatus>(c.status);
                o.base.cellBandwidthDownlink = c.cellBandwidthDownlinkKhz;
                o.rat = static_cast<V1_4::RadioTechnology>(c.rat);
                o.rfInfo.channelNumber(c.downlinkChannelNumber);
                o.contextIds = c.contextIds;
                o.physicalCellId = c.physicalCellId;

                return o;
            });
        INDICATE(currentPhysicalChannelConfigs_1_4(toHidl(type), out))
    }

    Status currentSignalStrength(hw::RadioIndicationType type, const network::SignalStrength& signalStrength) override
        INDICATE(currentSignalStrength_1_4(toHidl(type), toHidl(signalStrength)))
    Status imsNetworkStateChanged(hw::RadioIndicationType type) override INDICATE(imsNetworkStateChanged(toHidl(type)))

    Status networkScanResult(hw::RadioIndicationType type, const network::NetworkScanResult& result) override
    {
        V1_5::NetworkScanResult out;
        out.status = static_cast<V1_1::ScanStatus>(result.status);
        out.error = static_cast<V1_0::RadioError>(result.error);
        out.networkInfos = toHidl(result.networkInfos);
        INDICATE(networkScanResult_1_5(toHidl(type), out))
    }

    Status networkStateChanged(hw::RadioIndicationType type) override INDICATE(networkStateChanged(toHidl(type)))
    Status nitzTimeReceived(hw::RadioIndicationType type, const std::string& nitzTime, int64_t receivedTimeMs,
                            int64_t) override INDICATE(nitzTimeReceived(toHidl(type), nitzTime, receivedTimeMs))
    Status registrationFailed(hw::RadioIndicationType type, const network::CellIdentity& cellIdentity,
                              const std::string& chosenPlmn, int32_t domain, int32_t causeCode,
                              int32_t additionalCauseCode) override
        INDICATE(registrationFailed(toHidl(type), toHidl(cellIdentity), chosenPlmn, domain, causeCode,
                                    additionalCauseCode))
    Status restrictedStateChanged(hw::RadioIndicationType type, network::PhoneRestrictedState state) override
        INDICATE(restrictedStateChanged(toHidl(type), static_cast<V1_0::PhoneRestrictedState>(state)))

    Status suppSvcNotify(hw::RadioIndicationType type, const network::SuppSvcNotification& suppSvc) override
    {
        V1_0::SuppSvcNotification out;
        out.isMT = suppSvc.isMT;
        out.code = suppSvc.code;
        out.index = suppSvc.index;
        out.type = suppSvc.type;
        out.number = suppSvc.number;
        INDICATE(suppSvcNotify(toHidl(type), out))
    }

    Status voiceRadioTechChanged(hw::RadioIndicationType type, hw::RadioTechnology rat) override
        INDICATE(voiceRadioTechChanged(toHidl(type), static_cast<V1_0::RadioTechnology>(rat)))
    Status emergencyNetworkScanResult(hw::RadioIndicationType, const network::EmergencyRegResult&) override
    {
        return Status::ok();
    }

    Status cellularIdentifierDisclosed(hw::RadioIndicationType, const network::CellularIdentifierDisclosure&) override
    {
        return Status::ok();
    }

    Status securityAlgorithmsUpdated(hw::RadioIndicationType, const network::SecurityAlgorithmUpdate&) override
    {
        return Status::ok();
    }

  private:
    Radio* _radio;
};
}

network::SignalThresholdInfo toAidl(const V1_5::SignalThresholdInfo& in, V1_5::AccessNetwork ran)
{
    network::SignalThresholdInfo out;
    out.signalMeasurement = static_cast<int32_t>(in.signalMeasurement);
    out.hysteresisMs = in.hysteresisMs;
    out.hysteresisDb = in.hysteresisDb;
    out.thresholds = in.thresholds;
    out.isEnabled = in.isEnabled;
    out.ran = static_cast<hw::AccessNetwork>(ran);

    return out;
}

network::RadioAccessSpecifier toAidl(const V1_5::RadioAccessSpecifier& in)
{
    using Bands = V1_5::RadioAccessSpecifier::Bands;

    network::RadioAccessSpecifier out;
    out.accessNetwork = toAidlRan(in.radioAccessNetwork);

    switch (in.bands.getDiscriminator())
    {
        case Bands::hidl_discriminator::geranBands:
            out.bands.tag = network::RadioAccessSpecifierBands::geranBands;
            out.bands.bands = castVec<int32_t>(in.bands.geranBands());
            break;
        case Bands::hidl_discriminator::utranBands:
            out.bands.tag = network::RadioAccessSpecifierBands::utranBands;
            out.bands.bands = castVec<int32_t>(in.bands.utranBands());
            break;
        case Bands::hidl_discriminator::eutranBands:
            out.bands.tag = network::RadioAccessSpecifierBands::eutranBands;
            out.bands.bands = castVec<int32_t>(in.bands.eutranBands());
            break;
        case Bands::hidl_discriminator::ngranBands:
            out.bands.tag = network::RadioAccessSpecifierBands::ngranBands;
            out.bands.bands = castVec<int32_t>(in.bands.ngranBands());
            break;
    }

    out.channels = in.channels;

    return out;
}

network::NetworkScanRequest toAidl(const V1_5::NetworkScanRequest& in)
{
    network::NetworkScanRequest out;
    out.type = static_cast<int32_t>(in.type);
    out.interval = in.interval;
    out.specifiers = mapVec<network::RadioAccessSpecifier>(
        in.specifiers, [](const V1_5::RadioAccessSpecifier& s) { return toAidl(s); });
    out.maxSearchTime = in.maxSearchTime;
    out.incrementalResults = in.incrementalResults;
    out.incrementalResultsPeriodicity = in.incrementalResultsPeriodicity;
    out.mccMncs = toAidl(in.mccMncs);

    return out;
}

sp<network::IRadioNetworkResponse> makeNetworkResponse(Radio* radio)
{
    return new NetworkResponse(radio);
}

sp<network::IRadioNetworkIndication> makeNetworkIndication(Radio* radio)
{
    return new NetworkIndication(radio);
}
}
