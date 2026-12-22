#pragma once

#include <android/hardware/radio/1.5/IRadio.h>
#include <android/hardware/radio/1.5/IRadioIndication.h>
#include <android/hardware/radio/1.5/IRadioResponse.h>
#include <android/hardware/radio/config/1.1/IRadioConfig.h>
#include <android/hardware/radio/data/BnRadioDataIndication.h>
#include <android/hardware/radio/data/BnRadioDataResponse.h>
#include <android/hardware/radio/data/IRadioData.h>
#include <android/hardware/radio/messaging/BnRadioMessagingIndication.h>
#include <android/hardware/radio/messaging/BnRadioMessagingResponse.h>
#include <android/hardware/radio/messaging/IRadioMessaging.h>
#include <android/hardware/radio/modem/BnRadioModemIndication.h>
#include <android/hardware/radio/modem/BnRadioModemResponse.h>
#include <android/hardware/radio/modem/IRadioModem.h>
#include <android/hardware/radio/network/BnRadioNetworkIndication.h>
#include <android/hardware/radio/network/BnRadioNetworkResponse.h>
#include <android/hardware/radio/network/IRadioNetwork.h>
#include <android/hardware/radio/sim/BnRadioSimIndication.h>
#include <android/hardware/radio/sim/BnRadioSimResponse.h>
#include <android/hardware/radio/sim/IRadioSim.h>
#include <android/hardware/radio/voice/BnRadioVoiceIndication.h>
#include <android/hardware/radio/voice/BnRadioVoiceResponse.h>
#include <android/hardware/radio/voice/IRadioVoice.h>

#include <deque>
#include <functional>
#include <mutex>
#include <set>
#include <string>

#define RESPOND(...)                                                                                                   \
    {                                                                                                                  \
        sp<V1_5::IRadioResponse> r = _radio->response();                                                               \
        if (r != nullptr)                                                                                              \
            r->__VA_ARGS__.isOk();                                                                                     \
        return Status::ok();                                                                                           \
    }
#define INDICATE(...)                                                                                                  \
    {                                                                                                                  \
        sp<V1_5::IRadioIndication> i = _radio->indication();                                                           \
        if (i != nullptr)                                                                                              \
            i->__VA_ARGS__.isOk();                                                                                     \
        return Status::ok();                                                                                           \
    }

namespace shiba
{
using android::sp;
using android::binder::Status;
using android::hardware::hidl_bitfield;
using android::hardware::hidl_string;
using android::hardware::hidl_vec;
using android::hardware::Return;
using android::hardware::Void;

namespace hw = android::hardware::radio;
namespace V1_0 = android::hardware::radio::V1_0;
namespace V1_1 = android::hardware::radio::V1_1;
namespace V1_2 = android::hardware::radio::V1_2;
namespace V1_3 = android::hardware::radio::V1_3;
namespace V1_4 = android::hardware::radio::V1_4;
namespace V1_5 = android::hardware::radio::V1_5;
namespace data = android::hardware::radio::data;
namespace messaging = android::hardware::radio::messaging;
namespace modem = android::hardware::radio::modem;
namespace network = android::hardware::radio::network;
namespace sim = android::hardware::radio::sim;
namespace voice = android::hardware::radio::voice;

template <typename T>
hidl_vec<T> toHidl(const std::vector<T>& in)
{
    return hidl_vec<T>(in);
}

template <typename O, typename I>
hidl_vec<O> castVec(const std::vector<I>& in)
{
    hidl_vec<O> out(in.size());

    for (size_t i = 0; i < in.size(); i++)
        out[i] = static_cast<O>(in[i]);

    return out;
}

template <typename O, typename I>
std::vector<O> castVec(const hidl_vec<I>& in)
{
    std::vector<O> out(in.size());

    for (size_t i = 0; i < in.size(); i++)
        out[i] = static_cast<O>(in[i]);

    return out;
}

template <typename O, typename I, typename F>
hidl_vec<O> mapVec(const std::vector<I>& in, F convert)
{
    hidl_vec<O> out(in.size());

    for (size_t i = 0; i < in.size(); i++)
        out[i] = convert(in[i]);

    return out;
}

template <typename O, typename I, typename F>
std::vector<O> mapVec(const hidl_vec<I>& in, F convert)
{
    std::vector<O> out(in.size());

    for (size_t i = 0; i < in.size(); i++)
        out[i] = convert(in[i]);

    return out;
}

inline std::vector<std::string> toAidl(const hidl_vec<hidl_string>& in)
{
    return mapVec<std::string>(in, [](const hidl_string& s) { return std::string(s); });
}

inline hidl_vec<hidl_string> toHidl(const std::vector<std::string>& in)
{
    return mapVec<hidl_string>(in, [](const std::string& s) { return hidl_string(s); });
}

inline V1_0::RadioResponseInfo toHidl(const hw::RadioResponseInfo& in)
{
    V1_0::RadioResponseInfo out;
    out.type = static_cast<V1_0::RadioResponseType>(in.type);
    out.serial = in.serial;
    out.error = static_cast<V1_0::RadioError>(in.error);

    return out;
}

inline V1_0::RadioIndicationType toHidl(hw::RadioIndicationType in)
{
    return static_cast<V1_0::RadioIndicationType>(in);
}

class Radio : public V1_5::IRadio
{
  public:
    explicit Radio(const std::string& slot);

    sp<V1_5::IRadioResponse> response();
    sp<V1_5::IRadioIndication> indication();
    void simIoDone();
    bool takeImsiSerial(int32_t serial);

    Return<void> setResponseFunctions(const sp<V1_0::IRadioResponse>& radioResponse,
                                      const sp<V1_0::IRadioIndication>& radioIndication) override;

    Return<void> responseAcknowledgement() override;

    Return<void> getIccCardStatus(int32_t serial) override;
    Return<void> supplyIccPinForApp(int32_t serial, const hidl_string& pin, const hidl_string& aid) override;
    Return<void> supplyIccPukForApp(int32_t serial, const hidl_string& puk, const hidl_string& pin,
                                    const hidl_string& aid) override;

    Return<void> supplyIccPin2ForApp(int32_t serial, const hidl_string& pin2, const hidl_string& aid) override;
    Return<void> supplyIccPuk2ForApp(int32_t serial, const hidl_string& puk2, const hidl_string& pin2,
                                     const hidl_string& aid) override;

    Return<void> changeIccPinForApp(int32_t serial, const hidl_string& oldPin, const hidl_string& newPin,
                                    const hidl_string& aid) override;

    Return<void> changeIccPin2ForApp(int32_t serial, const hidl_string& oldPin2, const hidl_string& newPin2,
                                     const hidl_string& aid) override;

    Return<void> supplyNetworkDepersonalization(int32_t serial, const hidl_string& netPin) override;
    Return<void> getCurrentCalls(int32_t serial) override;
    Return<void> dial(int32_t serial, const V1_0::Dial& dialInfo) override;
    Return<void> getImsiForApp(int32_t serial, const hidl_string& aid) override;
    Return<void> hangup(int32_t serial, int32_t gsmIndex) override;
    Return<void> hangupWaitingOrBackground(int32_t serial) override;
    Return<void> hangupForegroundResumeBackground(int32_t serial) override;
    Return<void> switchWaitingOrHoldingAndActive(int32_t serial) override;
    Return<void> conference(int32_t serial) override;
    Return<void> rejectCall(int32_t serial) override;
    Return<void> getLastCallFailCause(int32_t serial) override;
    Return<void> getSignalStrength(int32_t serial) override;
    Return<void> getVoiceRegistrationState(int32_t serial) override;
    Return<void> getDataRegistrationState(int32_t serial) override;
    Return<void> getOperator(int32_t serial) override;
    Return<void> setRadioPower(int32_t serial, bool on) override;
    Return<void> sendDtmf(int32_t serial, const hidl_string& s) override;
    Return<void> sendSms(int32_t serial, const V1_0::GsmSmsMessage& message) override;
    Return<void> sendSMSExpectMore(int32_t serial, const V1_0::GsmSmsMessage& message) override;
    Return<void> setupDataCall(int32_t serial, V1_0::RadioTechnology, const V1_0::DataProfileInfo&, bool, bool,
                               bool) override;

    Return<void> iccIOForApp(int32_t serial, const V1_0::IccIo& iccIo) override;
    Return<void> sendUssd(int32_t serial, const hidl_string& ussd) override;
    Return<void> cancelPendingUssd(int32_t serial) override;
    Return<void> getClir(int32_t serial) override;
    Return<void> setClir(int32_t serial, int32_t status) override;
    Return<void> getCallForwardStatus(int32_t serial, const V1_0::CallForwardInfo& callInfo) override;
    Return<void> setCallForward(int32_t serial, const V1_0::CallForwardInfo& callInfo) override;
    Return<void> getCallWaiting(int32_t serial, int32_t serviceClass) override;
    Return<void> setCallWaiting(int32_t serial, bool enable, int32_t serviceClass) override;
    Return<void> acknowledgeLastIncomingGsmSms(int32_t serial, bool success,
                                               V1_0::SmsAcknowledgeFailCause cause) override;

    Return<void> acceptCall(int32_t serial) override;
    Return<void> deactivateDataCall(int32_t serial, int32_t, bool) override;
    Return<void> getFacilityLockForApp(int32_t serial, const hidl_string& facility, const hidl_string& password,
                                       int32_t serviceClass, const hidl_string& appId) override;

    Return<void> setFacilityLockForApp(int32_t serial, const hidl_string& facility, bool lockState,
                                       const hidl_string& password, int32_t serviceClass,
                                       const hidl_string& appId) override;

    Return<void> setBarringPassword(int32_t serial, const hidl_string& facility, const hidl_string& oldPassword,
                                    const hidl_string& newPassword) override;

    Return<void> getNetworkSelectionMode(int32_t serial) override;
    Return<void> setNetworkSelectionModeAutomatic(int32_t serial) override;
    Return<void> setNetworkSelectionModeManual(int32_t serial, const hidl_string& operatorNumeric) override;
    Return<void> getAvailableNetworks(int32_t serial) override;
    Return<void> startDtmf(int32_t serial, const hidl_string& s) override;
    Return<void> stopDtmf(int32_t serial) override;
    Return<void> getBasebandVersion(int32_t serial) override;
    Return<void> separateConnection(int32_t serial, int32_t gsmIndex) override;
    Return<void> setMute(int32_t serial, bool enable) override;
    Return<void> getMute(int32_t serial) override;
    Return<void> getClip(int32_t serial) override;
    Return<void> getDataCallList(int32_t serial) override;
    Return<void> setSuppServiceNotifications(int32_t serial, bool enable) override;
    Return<void> writeSmsToSim(int32_t serial, const V1_0::SmsWriteArgs& smsWriteArgs) override;
    Return<void> deleteSmsOnSim(int32_t serial, int32_t index) override;
    Return<void> setBandMode(int32_t serial, V1_0::RadioBandMode mode) override;
    Return<void> getAvailableBandModes(int32_t serial) override;
    Return<void> sendEnvelope(int32_t serial, const hidl_string& command) override;
    Return<void> sendTerminalResponseToSim(int32_t serial, const hidl_string& commandResponse) override;
    Return<void> handleStkCallSetupRequestFromSim(int32_t serial, bool accept) override;
    Return<void> explicitCallTransfer(int32_t serial) override;
    Return<void> setPreferredNetworkType(int32_t serial, V1_0::PreferredNetworkType) override;
    Return<void> getPreferredNetworkType(int32_t serial) override;
    Return<void> getNeighboringCids(int32_t serial) override;
    Return<void> setLocationUpdates(int32_t serial, bool enable) override;
    Return<void> setCdmaSubscriptionSource(int32_t serial, V1_0::CdmaSubscriptionSource cdmaSub) override;
    Return<void> setCdmaRoamingPreference(int32_t serial, V1_0::CdmaRoamingType type) override;
    Return<void> getCdmaRoamingPreference(int32_t serial) override;
    Return<void> setTTYMode(int32_t serial, V1_0::TtyMode mode) override;
    Return<void> getTTYMode(int32_t serial) override;
    Return<void> setPreferredVoicePrivacy(int32_t serial, bool enable) override;
    Return<void> getPreferredVoicePrivacy(int32_t serial) override;
    Return<void> sendCDMAFeatureCode(int32_t serial, const hidl_string& featureCode) override;
    Return<void> sendBurstDtmf(int32_t serial, const hidl_string& dtmf, int32_t on, int32_t off) override;
    Return<void> sendCdmaSms(int32_t serial, const V1_0::CdmaSmsMessage& sms) override;
    Return<void> acknowledgeLastIncomingCdmaSms(int32_t serial, const V1_0::CdmaSmsAck& smsAck) override;
    Return<void> getGsmBroadcastConfig(int32_t serial) override;
    Return<void> setGsmBroadcastConfig(int32_t serial,
                                       const hidl_vec<V1_0::GsmBroadcastSmsConfigInfo>& configInfo) override;

    Return<void> setGsmBroadcastActivation(int32_t serial, bool activate) override;
    Return<void> getCdmaBroadcastConfig(int32_t serial) override;
    Return<void> setCdmaBroadcastConfig(int32_t serial,
                                        const hidl_vec<V1_0::CdmaBroadcastSmsConfigInfo>& configInfo) override;

    Return<void> setCdmaBroadcastActivation(int32_t serial, bool activate) override;
    Return<void> getCDMASubscription(int32_t serial) override;
    Return<void> writeSmsToRuim(int32_t serial, const V1_0::CdmaSmsWriteArgs& cdmaSms) override;
    Return<void> deleteSmsOnRuim(int32_t serial, int32_t index) override;
    Return<void> getDeviceIdentity(int32_t serial) override;
    Return<void> exitEmergencyCallbackMode(int32_t serial) override;
    Return<void> getSmscAddress(int32_t serial) override;
    Return<void> setSmscAddress(int32_t serial, const hidl_string& smsc) override;
    Return<void> reportSmsMemoryStatus(int32_t serial, bool available) override;
    Return<void> reportStkServiceIsRunning(int32_t serial) override;
    Return<void> getCdmaSubscriptionSource(int32_t serial) override;
    Return<void> requestIsimAuthentication(int32_t serial, const hidl_string&) override;
    Return<void> acknowledgeIncomingGsmSmsWithPdu(int32_t serial, bool success, const hidl_string& ackPdu) override;
    Return<void> sendEnvelopeWithStatus(int32_t serial, const hidl_string& contents) override;
    Return<void> getVoiceRadioTechnology(int32_t serial) override;
    Return<void> getCellInfoList(int32_t serial) override;
    Return<void> setCellInfoListRate(int32_t serial, int32_t rate) override;
    Return<void> setInitialAttachApn(int32_t serial, const V1_0::DataProfileInfo&, bool, bool) override;
    Return<void> getImsRegistrationState(int32_t serial) override;
    Return<void> sendImsSms(int32_t serial, const V1_0::ImsSmsMessage& message) override;
    Return<void> iccTransmitApduBasicChannel(int32_t serial, const V1_0::SimApdu& message) override;
    Return<void> iccOpenLogicalChannel(int32_t serial, const hidl_string& aid, int32_t p2) override;
    Return<void> iccCloseLogicalChannel(int32_t serial, int32_t channelId) override;
    Return<void> iccTransmitApduLogicalChannel(int32_t serial, const V1_0::SimApdu& message) override;
    Return<void> nvReadItem(int32_t serial, V1_0::NvItem itemId) override;
    Return<void> nvWriteItem(int32_t serial, const V1_0::NvWriteItem& item) override;
    Return<void> nvWriteCdmaPrl(int32_t serial, const hidl_vec<uint8_t>& prl) override;
    Return<void> nvResetConfig(int32_t serial, V1_0::ResetNvType resetType) override;
    Return<void> setUiccSubscription(int32_t serial, const V1_0::SelectUiccSub& uiccSub) override;
    Return<void> setDataAllowed(int32_t serial, bool allow) override;
    Return<void> getHardwareConfig(int32_t serial) override;
    Return<void> requestIccSimAuthentication(int32_t serial, int32_t authContext, const hidl_string& authData,
                                             const hidl_string& aid) override;

    Return<void> setDataProfile(int32_t serial, const hidl_vec<V1_0::DataProfileInfo>&, bool) override;
    Return<void> requestShutdown(int32_t serial) override;
    Return<void> getRadioCapability(int32_t serial) override;
    Return<void> setRadioCapability(int32_t serial, const V1_0::RadioCapability& rc) override;
    Return<void> startLceService(int32_t serial, int32_t, bool) override;
    Return<void> stopLceService(int32_t serial) override;
    Return<void> pullLceData(int32_t serial) override;
    Return<void> getModemActivityInfo(int32_t serial) override;
    Return<void> setAllowedCarriers(int32_t serial, bool, const V1_0::CarrierRestrictions&) override;
    Return<void> getAllowedCarriers(int32_t serial) override;
    Return<void> sendDeviceState(int32_t serial, V1_0::DeviceStateType deviceStateType, bool state) override;
    Return<void> setIndicationFilter(int32_t serial, hidl_bitfield<V1_0::IndicationFilter>) override;
    Return<void> setSimCardPower(int32_t serial, bool) override;
    Return<void> setCarrierInfoForImsiEncryption(int32_t serial, const V1_1::ImsiEncryptionInfo& info) override;
    Return<void> setSimCardPower_1_1(int32_t serial, V1_1::CardPowerState powerUp) override;
    Return<void> startNetworkScan(int32_t serial, const V1_1::NetworkScanRequest&) override;
    Return<void> stopNetworkScan(int32_t serial) override;
    Return<void> startKeepalive(int32_t serial, const V1_1::KeepaliveRequest& keepalive) override;
    Return<void> stopKeepalive(int32_t serial, int32_t sessionHandle) override;
    Return<void> startNetworkScan_1_2(int32_t serial, const V1_2::NetworkScanRequest&) override;
    Return<void> setIndicationFilter_1_2(int32_t serial, hidl_bitfield<V1_2::IndicationFilter>) override;
    Return<void> setSignalStrengthReportingCriteria(int32_t serial, int32_t, int32_t, const hidl_vec<int32_t>&,
                                                    V1_2::AccessNetwork) override;

    Return<void> setLinkCapacityReportingCriteria(int32_t serial, int32_t, int32_t, int32_t, const hidl_vec<int32_t>&,
                                                  const hidl_vec<int32_t>&, V1_2::AccessNetwork) override;

    Return<void> setupDataCall_1_2(int32_t serial, V1_2::AccessNetwork, const V1_0::DataProfileInfo&, bool, bool, bool,
                                   V1_2::DataRequestReason, const hidl_vec<hidl_string>&,
                                   const hidl_vec<hidl_string>&) override;

    Return<void> deactivateDataCall_1_2(int32_t serial, int32_t cid, V1_2::DataRequestReason reason) override;
    Return<void> setSystemSelectionChannels(int32_t serial, bool, const hidl_vec<V1_1::RadioAccessSpecifier>&) override;
    Return<void> enableModem(int32_t serial, bool on) override;
    Return<void> getModemStackStatus(int32_t serial) override;
    Return<void> setupDataCall_1_4(int32_t serial, V1_4::AccessNetwork, const V1_4::DataProfileInfo&, bool,
                                   V1_2::DataRequestReason, const hidl_vec<hidl_string>&,
                                   const hidl_vec<hidl_string>&) override;

    Return<void> setInitialAttachApn_1_4(int32_t serial, const V1_4::DataProfileInfo&) override;
    Return<void> setDataProfile_1_4(int32_t serial, const hidl_vec<V1_4::DataProfileInfo>&) override;
    Return<void> emergencyDial(int32_t serial, const V1_0::Dial& dialInfo,
                               hidl_bitfield<V1_4::EmergencyServiceCategory> categories,
                               const hidl_vec<hidl_string>& urns, V1_4::EmergencyCallRouting routing,
                               bool hasKnownUserIntentEmergency, bool isTesting) override;

    Return<void> startNetworkScan_1_4(int32_t serial, const V1_2::NetworkScanRequest&) override;
    Return<void> getPreferredNetworkTypeBitmap(int32_t serial) override;
    Return<void> setPreferredNetworkTypeBitmap(int32_t serial,
                                               hidl_bitfield<V1_4::RadioAccessFamily> networkTypeBitmap) override;

    Return<void> setAllowedCarriers_1_4(int32_t serial, const V1_4::CarrierRestrictionsWithPriority& carriers,
                                        V1_4::SimLockMultiSimPolicy multiSimPolicy) override;

    Return<void> getAllowedCarriers_1_4(int32_t serial) override;
    Return<void> getSignalStrength_1_4(int32_t serial) override;
    Return<void> setSignalStrengthReportingCriteria_1_5(int32_t serial,
                                                        const V1_5::SignalThresholdInfo& signalThresholdInfo,
                                                        V1_5::AccessNetwork accessNetwork) override;

    Return<void> setLinkCapacityReportingCriteria_1_5(int32_t serial, int32_t hysteresisMs, int32_t hysteresisDlKbps,
                                                      int32_t hysteresisUlKbps,
                                                      const hidl_vec<int32_t>& thresholdsDownlinkKbps,
                                                      const hidl_vec<int32_t>& thresholdsUplinkKbps,
                                                      V1_5::AccessNetwork accessNetwork) override;

    Return<void> enableUiccApplications(int32_t serial, bool enable) override;
    Return<void> areUiccApplicationsEnabled(int32_t serial) override;
    Return<void> setSystemSelectionChannels_1_5(int32_t serial, bool specifyChannels,
                                                const hidl_vec<V1_5::RadioAccessSpecifier>& specifiers) override;

    Return<void> startNetworkScan_1_5(int32_t serial, const V1_5::NetworkScanRequest& request) override;
    Return<void> setupDataCall_1_5(int32_t serial, V1_5::AccessNetwork accessNetwork,
                                   const V1_5::DataProfileInfo& dataProfileInfo, bool roamingAllowed,
                                   V1_2::DataRequestReason reason, const hidl_vec<V1_5::LinkAddress>& addresses,
                                   const hidl_vec<hidl_string>& dnses) override;

    Return<void> setInitialAttachApn_1_5(int32_t serial, const V1_5::DataProfileInfo& dataProfileInfo) override;
    Return<void> setDataProfile_1_5(int32_t serial, const hidl_vec<V1_5::DataProfileInfo>& profiles) override;
    Return<void> setRadioPower_1_5(int32_t serial, bool powerOn, bool forEmergencyCall,
                                   bool preferredForEmergencyCall) override;

    Return<void> setIndicationFilter_1_5(int32_t serial,
                                         hidl_bitfield<V1_5::IndicationFilter> indicationFilter) override;

    Return<void> getBarringInfo(int32_t serial) override;
    Return<void> getVoiceRegistrationState_1_5(int32_t serial) override;
    Return<void> getDataRegistrationState_1_5(int32_t serial) override;
    Return<void> setNetworkSelectionModeManual_1_5(int32_t serial, const hidl_string& operatorNumeric,
                                                   V1_5::RadioAccessNetworks ran) override;

    Return<void> sendCdmaSmsExpectMore(int32_t serial, const V1_0::CdmaSmsMessage& sms) override;
    Return<void> supplySimDepersonalization(int32_t serial, V1_5::PersoSubstate persoType,
                                            const hidl_string& controlKey) override;

  private:
    std::string _slot;
    std::mutex _lock;
    std::deque<std::function<void()>> _simIo;

    bool _simIoBusy = false;
    std::set<int32_t> _imsiSerials;

    void queueSimIo(std::function<void()> request);
    sp<V1_5::IRadioResponse> _response;
    sp<V1_5::IRadioIndication> _indication;
    sp<data::IRadioData> _data;
    sp<messaging::IRadioMessaging> _messaging;
    sp<modem::IRadioModem> _modem;
    sp<network::IRadioNetwork> _network;
    sp<sim::IRadioSim> _sim;
    sp<voice::IRadioVoice> _voice;
    sp<data::IRadioDataResponse> _dataResponse;
    sp<data::IRadioDataIndication> _dataIndication;
    sp<messaging::IRadioMessagingResponse> _messagingResponse;
    sp<messaging::IRadioMessagingIndication> _messagingIndication;
    sp<modem::IRadioModemResponse> _modemResponse;
    sp<modem::IRadioModemIndication> _modemIndication;
    sp<network::IRadioNetworkResponse> _networkResponse;
    sp<network::IRadioNetworkIndication> _networkIndication;
    sp<sim::IRadioSimResponse> _simResponse;
    sp<sim::IRadioSimIndication> _simIndication;
    sp<voice::IRadioVoiceResponse> _voiceResponse;
    sp<voice::IRadioVoiceIndication> _voiceIndication;
};

sp<data::IRadioDataResponse> makeDataResponse(Radio* radio);
sp<data::IRadioDataIndication> makeDataIndication(Radio* radio);
sp<messaging::IRadioMessagingResponse> makeMessagingResponse(Radio* radio);
sp<messaging::IRadioMessagingIndication> makeMessagingIndication(Radio* radio);
sp<modem::IRadioModemResponse> makeModemResponse(Radio* radio);
sp<modem::IRadioModemIndication> makeModemIndication(Radio* radio);
sp<network::IRadioNetworkResponse> makeNetworkResponse(Radio* radio);
sp<network::IRadioNetworkIndication> makeNetworkIndication(Radio* radio);
sp<sim::IRadioSimResponse> makeSimResponse(Radio* radio);
sp<sim::IRadioSimIndication> makeSimIndication(Radio* radio);
sp<voice::IRadioVoiceResponse> makeVoiceResponse(Radio* radio);
sp<voice::IRadioVoiceIndication> makeVoiceIndication(Radio* radio);
sp<android::hardware::radio::config::V1_1::IRadioConfig> makeConfig();

data::DataProfileInfo toAidl(const V1_5::DataProfileInfo& in);
data::LinkAddress toAidl(const V1_5::LinkAddress& in);
data::KeepaliveRequest toAidl(const V1_1::KeepaliveRequest& in);
network::SignalThresholdInfo toAidl(const V1_5::SignalThresholdInfo& in, V1_5::AccessNetwork ran);
network::RadioAccessSpecifier toAidl(const V1_5::RadioAccessSpecifier& in);
network::NetworkScanRequest toAidl(const V1_5::NetworkScanRequest& in);
messaging::GsmSmsMessage toAidl(const V1_0::GsmSmsMessage& in);
messaging::CdmaSmsMessage toAidl(const V1_0::CdmaSmsMessage& in);
messaging::ImsSmsMessage toAidl(const V1_0::ImsSmsMessage& in);
voice::Dial toAidl(const V1_0::Dial& in);
voice::CallForwardInfo toAidl(const V1_0::CallForwardInfo& in);
sim::IccIo toAidl(const V1_0::IccIo& in);
sim::SimApdu toAidl(const V1_0::SimApdu& in);
sim::CarrierRestrictions toAidl(const V1_4::CarrierRestrictionsWithPriority& in);
modem::RadioCapability toAidl(const V1_0::RadioCapability& in);
V1_0::RadioCapability toHidl(const modem::RadioCapability& in);
}
