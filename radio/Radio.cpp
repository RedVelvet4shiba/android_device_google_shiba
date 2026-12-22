#include "Radio.h"

#include <binder/IServiceManager.h>

namespace shiba
{
namespace
{
template <typename T>
sp<T> getAidl(const std::string& slot)
{
    sp<T> service = android::waitForVintfService<T>(android::String16(slot.c_str()));
    if (service == nullptr)
        exit(1);

    return service;
}

V1_0::RadioResponseInfo notSupported(int32_t serial)
{
    V1_0::RadioResponseInfo info;
    info.type = V1_0::RadioResponseType::SOLICITED;
    info.serial = serial;
    info.error = V1_0::RadioError::REQUEST_NOT_SUPPORTED;

    return info;
}
}

Radio::Radio(const std::string& slot) : _slot(slot)
{
    _data = getAidl<data::IRadioData>(slot);
    _messaging = getAidl<messaging::IRadioMessaging>(slot);
    _modem = getAidl<modem::IRadioModem>(slot);
    _network = getAidl<network::IRadioNetwork>(slot);
    _sim = getAidl<sim::IRadioSim>(slot);
    _voice = getAidl<voice::IRadioVoice>(slot);
    _dataResponse = makeDataResponse(this);
    _dataIndication = makeDataIndication(this);
    _messagingResponse = makeMessagingResponse(this);
    _messagingIndication = makeMessagingIndication(this);
    _modemResponse = makeModemResponse(this);
    _modemIndication = makeModemIndication(this);
    _networkResponse = makeNetworkResponse(this);
    _networkIndication = makeNetworkIndication(this);
    _simResponse = makeSimResponse(this);
    _simIndication = makeSimIndication(this);
    _voiceResponse = makeVoiceResponse(this);
    _voiceIndication = makeVoiceIndication(this);
}

sp<V1_5::IRadioResponse> Radio::response()
{
    std::lock_guard<std::mutex> lock(_lock);

    return _response;
}

sp<V1_5::IRadioIndication> Radio::indication()
{
    std::lock_guard<std::mutex> lock(_lock);

    return _indication;
}

void Radio::queueSimIo(std::function<void()> request)
{
    {
        std::lock_guard<std::mutex> lock(_lock);

        if (_simIoBusy)
        {
            _simIo.push_back(request);

            return;
        }

        _simIoBusy = true;
    }

    request();
}

void Radio::simIoDone()
{
    std::function<void()> next;
    {
        std::lock_guard<std::mutex> lock(_lock);

        if (_simIo.empty())
        {
            _simIoBusy = false;

            return;
        }

        next = _simIo.front();
        _simIo.pop_front();
    }

    next();
}

bool Radio::takeImsiSerial(int32_t serial)
{
    std::lock_guard<std::mutex> lock(_lock);

    return _imsiSerials.erase(serial) > 0;
}

Return<void> Radio::setResponseFunctions(const sp<V1_0::IRadioResponse>& radioResponse,
                                         const sp<V1_0::IRadioIndication>& radioIndication)
{
    {
        std::lock_guard<std::mutex> lock(_lock);
        _response = V1_5::IRadioResponse::castFrom(radioResponse);
        _indication = V1_5::IRadioIndication::castFrom(radioIndication);
        _simIo.clear();
        _simIoBusy = false;
    }

    _data->setResponseFunctions(_dataResponse, _dataIndication);
    _messaging->setResponseFunctions(_messagingResponse, _messagingIndication);
    _network->setResponseFunctions(_networkResponse, _networkIndication);
    _sim->setResponseFunctions(_simResponse, _simIndication);
    _voice->setResponseFunctions(_voiceResponse, _voiceIndication);
    _modem->setResponseFunctions(_modemResponse, _modemIndication);

    return Void();
}

Return<void> Radio::responseAcknowledgement()
{
    _modem->responseAcknowledgement();

    return Void();
}

Return<void> Radio::getIccCardStatus(int32_t serial)
{
    _sim->getIccCardStatus(serial);

    return Void();
}

Return<void> Radio::supplyIccPinForApp(int32_t serial, const hidl_string& pin, const hidl_string& aid)
{
    _sim->supplyIccPinForApp(serial, pin, aid);

    return Void();
}

Return<void> Radio::supplyIccPukForApp(int32_t serial, const hidl_string& puk, const hidl_string& pin,
                                       const hidl_string& aid)
{
    _sim->supplyIccPukForApp(serial, puk, pin, aid);

    return Void();
}

Return<void> Radio::supplyIccPin2ForApp(int32_t serial, const hidl_string& pin2, const hidl_string& aid)
{
    _sim->supplyIccPin2ForApp(serial, pin2, aid);

    return Void();
}

Return<void> Radio::supplyIccPuk2ForApp(int32_t serial, const hidl_string& puk2, const hidl_string& pin2,
                                        const hidl_string& aid)
{
    _sim->supplyIccPuk2ForApp(serial, puk2, pin2, aid);

    return Void();
}

Return<void> Radio::changeIccPinForApp(int32_t serial, const hidl_string& oldPin, const hidl_string& newPin,
                                       const hidl_string& aid)
{
    _sim->changeIccPinForApp(serial, oldPin, newPin, aid);

    return Void();
}

Return<void> Radio::changeIccPin2ForApp(int32_t serial, const hidl_string& oldPin2, const hidl_string& newPin2,
                                        const hidl_string& aid)
{
    _sim->changeIccPin2ForApp(serial, oldPin2, newPin2, aid);

    return Void();
}

Return<void> Radio::supplyNetworkDepersonalization(int32_t serial, const hidl_string& netPin)
{
    _network->supplyNetworkDepersonalization(serial, netPin);

    return Void();
}

Return<void> Radio::getCurrentCalls(int32_t serial)
{
    _voice->getCurrentCalls(serial);

    return Void();
}

Return<void> Radio::dial(int32_t serial, const V1_0::Dial& dialInfo)
{
    _voice->dial(serial, toAidl(dialInfo));

    return Void();
}

Return<void> Radio::getImsiForApp(int32_t serial, const hidl_string& aid)
{
    sim::IccIo io;
    io.command = 0xb0;
    io.fileId = 0x6f07;
    io.path = "3F007FFF";
    io.p3 = 9;
    io.aid = aid;
    {
        std::lock_guard<std::mutex> lock(_lock);
        _imsiSerials.insert(serial);
    }

    queueSimIo([this, serial, io]() { _sim->iccIoForApp(serial, io); });

    return Void();
}

Return<void> Radio::hangup(int32_t serial, int32_t gsmIndex)
{
    _voice->hangup(serial, gsmIndex);

    return Void();
}

Return<void> Radio::hangupWaitingOrBackground(int32_t serial)
{
    _voice->hangupWaitingOrBackground(serial);

    return Void();
}

Return<void> Radio::hangupForegroundResumeBackground(int32_t serial)
{
    _voice->hangupForegroundResumeBackground(serial);

    return Void();
}

Return<void> Radio::switchWaitingOrHoldingAndActive(int32_t serial)
{
    _voice->switchWaitingOrHoldingAndActive(serial);

    return Void();
}

Return<void> Radio::conference(int32_t serial)
{
    _voice->conference(serial);

    return Void();
}

Return<void> Radio::rejectCall(int32_t serial)
{
    _voice->rejectCall(serial);

    return Void();
}

Return<void> Radio::getLastCallFailCause(int32_t serial)
{
    _voice->getLastCallFailCause(serial);

    return Void();
}

Return<void> Radio::getSignalStrength(int32_t serial)
{
    _network->getSignalStrength(serial);

    return Void();
}

Return<void> Radio::getVoiceRegistrationState(int32_t serial)
{
    _network->getVoiceRegistrationState(serial);

    return Void();
}

Return<void> Radio::getDataRegistrationState(int32_t serial)
{
    _network->getDataRegistrationState(serial);

    return Void();
}

Return<void> Radio::getOperator(int32_t serial)
{
    _network->getOperator(serial);

    return Void();
}

Return<void> Radio::setRadioPower(int32_t serial, bool on)
{
    _modem->setRadioPower(serial, on, false, false);

    return Void();
}

Return<void> Radio::sendDtmf(int32_t serial, const hidl_string& s)
{
    _voice->sendDtmf(serial, s);

    return Void();
}

Return<void> Radio::sendSms(int32_t serial, const V1_0::GsmSmsMessage& message)
{
    _messaging->sendSms(serial, toAidl(message));

    return Void();
}

Return<void> Radio::sendSMSExpectMore(int32_t serial, const V1_0::GsmSmsMessage& message)
{
    _messaging->sendSmsExpectMore(serial, toAidl(message));

    return Void();
}

Return<void> Radio::setupDataCall(int32_t serial, V1_0::RadioTechnology, const V1_0::DataProfileInfo&, bool, bool, bool)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setupDataCallResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::iccIOForApp(int32_t serial, const V1_0::IccIo& iccIo)
{
    sim::IccIo io = toAidl(iccIo);
    queueSimIo([this, serial, io]() { _sim->iccIoForApp(serial, io); });

    return Void();
}

Return<void> Radio::sendUssd(int32_t serial, const hidl_string& ussd)
{
    _voice->sendUssd(serial, ussd);

    return Void();
}

Return<void> Radio::cancelPendingUssd(int32_t serial)
{
    _voice->cancelPendingUssd(serial);

    return Void();
}

Return<void> Radio::getClir(int32_t serial)
{
    _voice->getClir(serial);

    return Void();
}

Return<void> Radio::setClir(int32_t serial, int32_t status)
{
    _voice->setClir(serial, status);

    return Void();
}

Return<void> Radio::getCallForwardStatus(int32_t serial, const V1_0::CallForwardInfo& callInfo)
{
    _voice->getCallForwardStatus(serial, toAidl(callInfo));

    return Void();
}

Return<void> Radio::setCallForward(int32_t serial, const V1_0::CallForwardInfo& callInfo)
{
    _voice->setCallForward(serial, toAidl(callInfo));

    return Void();
}

Return<void> Radio::getCallWaiting(int32_t serial, int32_t serviceClass)
{
    _voice->getCallWaiting(serial, serviceClass);

    return Void();
}

Return<void> Radio::setCallWaiting(int32_t serial, bool enable, int32_t serviceClass)
{
    _voice->setCallWaiting(serial, enable, serviceClass);

    return Void();
}

Return<void> Radio::acknowledgeLastIncomingGsmSms(int32_t serial, bool success, V1_0::SmsAcknowledgeFailCause cause)
{
    _messaging->acknowledgeLastIncomingGsmSms(serial, success, static_cast<messaging::SmsAcknowledgeFailCause>(cause));

    return Void();
}

Return<void> Radio::acceptCall(int32_t serial)
{
    _voice->acceptCall(serial);

    return Void();
}

Return<void> Radio::deactivateDataCall(int32_t serial, int32_t cid, bool)
{
    _data->deactivateDataCall(serial, cid, data::DataRequestReason::NORMAL);

    return Void();
}

Return<void> Radio::getFacilityLockForApp(int32_t serial, const hidl_string& facility, const hidl_string& password,
                                          int32_t serviceClass, const hidl_string& appId)
{
    _sim->getFacilityLockForApp(serial, facility, password, serviceClass, appId);

    return Void();
}

Return<void> Radio::setFacilityLockForApp(int32_t serial, const hidl_string& facility, bool lockState,
                                          const hidl_string& password, int32_t serviceClass, const hidl_string& appId)
{
    _sim->setFacilityLockForApp(serial, facility, lockState, password, serviceClass, appId);

    return Void();
}

Return<void> Radio::setBarringPassword(int32_t serial, const hidl_string& facility, const hidl_string& oldPassword,
                                       const hidl_string& newPassword)
{
    _network->setBarringPassword(serial, facility, oldPassword, newPassword);

    return Void();
}

Return<void> Radio::getNetworkSelectionMode(int32_t serial)
{
    _network->getNetworkSelectionMode(serial);

    return Void();
}

Return<void> Radio::setNetworkSelectionModeAutomatic(int32_t serial)
{
    _network->setNetworkSelectionModeAutomatic(serial);

    return Void();
}

Return<void> Radio::setNetworkSelectionModeManual(int32_t serial, const hidl_string& operatorNumeric)
{
    _network->setNetworkSelectionModeManual(serial, operatorNumeric, hw::AccessNetwork::UNKNOWN);

    return Void();
}

Return<void> Radio::getAvailableNetworks(int32_t serial)
{
    _network->getAvailableNetworks(serial);

    return Void();
}

Return<void> Radio::startDtmf(int32_t serial, const hidl_string& s)
{
    _voice->startDtmf(serial, s);

    return Void();
}

Return<void> Radio::stopDtmf(int32_t serial)
{
    _voice->stopDtmf(serial);

    return Void();
}

Return<void> Radio::getBasebandVersion(int32_t serial)
{
    _modem->getBasebandVersion(serial);

    return Void();
}

Return<void> Radio::separateConnection(int32_t serial, int32_t gsmIndex)
{
    _voice->separateConnection(serial, gsmIndex);

    return Void();
}

Return<void> Radio::setMute(int32_t serial, bool enable)
{
    _voice->setMute(serial, enable);

    return Void();
}

Return<void> Radio::getMute(int32_t serial)
{
    _voice->getMute(serial);

    return Void();
}

Return<void> Radio::getClip(int32_t serial)
{
    _voice->getClip(serial);

    return Void();
}

Return<void> Radio::getDataCallList(int32_t serial)
{
    _data->getDataCallList(serial);

    return Void();
}

Return<void> Radio::setSuppServiceNotifications(int32_t serial, bool enable)
{
    _network->setSuppServiceNotifications(serial, enable);

    return Void();
}

Return<void> Radio::writeSmsToSim(int32_t serial, const V1_0::SmsWriteArgs& smsWriteArgs)
{
    messaging::SmsWriteArgs args;
    args.status = static_cast<int32_t>(smsWriteArgs.status);
    args.pdu = smsWriteArgs.pdu;
    args.smsc = smsWriteArgs.smsc;
    _messaging->writeSmsToSim(serial, args);

    return Void();
}

Return<void> Radio::deleteSmsOnSim(int32_t serial, int32_t index)
{
    _messaging->deleteSmsOnSim(serial, index);

    return Void();
}

Return<void> Radio::setBandMode(int32_t serial, V1_0::RadioBandMode mode)
{
    _network->setBandMode(serial, static_cast<network::RadioBandMode>(mode));

    return Void();
}

Return<void> Radio::getAvailableBandModes(int32_t serial)
{
    _network->getAvailableBandModes(serial);

    return Void();
}

Return<void> Radio::sendEnvelope(int32_t serial, const hidl_string& command)
{
    _sim->sendEnvelope(serial, command);

    return Void();
}

Return<void> Radio::sendTerminalResponseToSim(int32_t serial, const hidl_string& commandResponse)
{
    _sim->sendTerminalResponseToSim(serial, commandResponse);

    return Void();
}

Return<void> Radio::handleStkCallSetupRequestFromSim(int32_t serial, bool accept)
{
    _voice->handleStkCallSetupRequestFromSim(serial, accept);

    return Void();
}

Return<void> Radio::explicitCallTransfer(int32_t serial)
{
    _voice->explicitCallTransfer(serial);

    return Void();
}

Return<void> Radio::setPreferredNetworkType(int32_t serial, V1_0::PreferredNetworkType)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setPreferredNetworkTypeResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::getPreferredNetworkType(int32_t serial)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->getPreferredNetworkTypeResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::getNeighboringCids(int32_t serial)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->getNeighboringCidsResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::setLocationUpdates(int32_t serial, bool enable)
{
    _network->setLocationUpdates(serial, enable);

    return Void();
}

Return<void> Radio::setCdmaSubscriptionSource(int32_t serial, V1_0::CdmaSubscriptionSource cdmaSub)
{
    _sim->setCdmaSubscriptionSource(serial, static_cast<sim::CdmaSubscriptionSource>(cdmaSub));

    return Void();
}

Return<void> Radio::setCdmaRoamingPreference(int32_t serial, V1_0::CdmaRoamingType type)
{
    _network->setCdmaRoamingPreference(serial, static_cast<network::CdmaRoamingType>(type));

    return Void();
}

Return<void> Radio::getCdmaRoamingPreference(int32_t serial)
{
    _network->getCdmaRoamingPreference(serial);

    return Void();
}

Return<void> Radio::setTTYMode(int32_t serial, V1_0::TtyMode mode)
{
    _voice->setTtyMode(serial, static_cast<voice::TtyMode>(mode));

    return Void();
}

Return<void> Radio::getTTYMode(int32_t serial)
{
    _voice->getTtyMode(serial);

    return Void();
}

Return<void> Radio::setPreferredVoicePrivacy(int32_t serial, bool enable)
{
    _voice->setPreferredVoicePrivacy(serial, enable);

    return Void();
}

Return<void> Radio::getPreferredVoicePrivacy(int32_t serial)
{
    _voice->getPreferredVoicePrivacy(serial);

    return Void();
}

Return<void> Radio::sendCDMAFeatureCode(int32_t serial, const hidl_string& featureCode)
{
    _voice->sendCdmaFeatureCode(serial, featureCode);

    return Void();
}

Return<void> Radio::sendBurstDtmf(int32_t serial, const hidl_string& dtmf, int32_t on, int32_t off)
{
    _voice->sendBurstDtmf(serial, dtmf, on, off);

    return Void();
}

Return<void> Radio::sendCdmaSms(int32_t serial, const V1_0::CdmaSmsMessage& sms)
{
    _messaging->sendCdmaSms(serial, toAidl(sms));

    return Void();
}

Return<void> Radio::acknowledgeLastIncomingCdmaSms(int32_t serial, const V1_0::CdmaSmsAck& smsAck)
{
    messaging::CdmaSmsAck ack;
    ack.errorClass = smsAck.errorClass != V1_0::CdmaSmsErrorClass::NO_ERROR;
    ack.smsCauseCode = smsAck.smsCauseCode;
    _messaging->acknowledgeLastIncomingCdmaSms(serial, ack);

    return Void();
}

Return<void> Radio::getGsmBroadcastConfig(int32_t serial)
{
    _messaging->getGsmBroadcastConfig(serial);

    return Void();
}

Return<void> Radio::setGsmBroadcastConfig(int32_t serial, const hidl_vec<V1_0::GsmBroadcastSmsConfigInfo>& configInfo)
{
    _messaging->setGsmBroadcastConfig(
        serial, mapVec<messaging::GsmBroadcastSmsConfigInfo>(configInfo, [](const V1_0::GsmBroadcastSmsConfigInfo& in)
        {
            messaging::GsmBroadcastSmsConfigInfo out;
            out.fromServiceId = in.fromServiceId;
            out.toServiceId = in.toServiceId;
            out.fromCodeScheme = in.fromCodeScheme;
            out.toCodeScheme = in.toCodeScheme;
            out.selected = in.selected;

            return out;
        }));

    return Void();
}

Return<void> Radio::setGsmBroadcastActivation(int32_t serial, bool activate)
{
    _messaging->setGsmBroadcastActivation(serial, activate);

    return Void();
}

Return<void> Radio::getCdmaBroadcastConfig(int32_t serial)
{
    _messaging->getCdmaBroadcastConfig(serial);

    return Void();
}

Return<void> Radio::setCdmaBroadcastConfig(int32_t serial, const hidl_vec<V1_0::CdmaBroadcastSmsConfigInfo>& configInfo)
{
    _messaging->setCdmaBroadcastConfig(serial, mapVec<messaging::CdmaBroadcastSmsConfigInfo>(
                                                   configInfo, [](const V1_0::CdmaBroadcastSmsConfigInfo& in)
                                                   {
                                                       messaging::CdmaBroadcastSmsConfigInfo out;
                                                       out.serviceCategory = in.serviceCategory;
                                                       out.language = in.language;
                                                       out.selected = in.selected;

                                                       return out;
                                                   }));

    return Void();
}

Return<void> Radio::setCdmaBroadcastActivation(int32_t serial, bool activate)
{
    _messaging->setCdmaBroadcastActivation(serial, activate);

    return Void();
}

Return<void> Radio::getCDMASubscription(int32_t serial)
{
    _sim->getCdmaSubscription(serial);

    return Void();
}

Return<void> Radio::writeSmsToRuim(int32_t serial, const V1_0::CdmaSmsWriteArgs& cdmaSms)
{
    messaging::CdmaSmsWriteArgs args;
    args.status = static_cast<int32_t>(cdmaSms.status);
    args.message = toAidl(cdmaSms.message);
    _messaging->writeSmsToRuim(serial, args);

    return Void();
}

Return<void> Radio::deleteSmsOnRuim(int32_t serial, int32_t index)
{
    _messaging->deleteSmsOnRuim(serial, index);

    return Void();
}

Return<void> Radio::getDeviceIdentity(int32_t serial)
{
    _modem->getDeviceIdentity(serial);

    return Void();
}

Return<void> Radio::exitEmergencyCallbackMode(int32_t serial)
{
    _voice->exitEmergencyCallbackMode(serial);

    return Void();
}

Return<void> Radio::getSmscAddress(int32_t serial)
{
    _messaging->getSmscAddress(serial);

    return Void();
}

Return<void> Radio::setSmscAddress(int32_t serial, const hidl_string& smsc)
{
    _messaging->setSmscAddress(serial, smsc);

    return Void();
}

Return<void> Radio::reportSmsMemoryStatus(int32_t serial, bool available)
{
    _messaging->reportSmsMemoryStatus(serial, available);

    return Void();
}

Return<void> Radio::reportStkServiceIsRunning(int32_t serial)
{
    _sim->reportStkServiceIsRunning(serial);

    return Void();
}

Return<void> Radio::getCdmaSubscriptionSource(int32_t serial)
{
    _sim->getCdmaSubscriptionSource(serial);

    return Void();
}

Return<void> Radio::requestIsimAuthentication(int32_t serial, const hidl_string&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->requestIsimAuthenticationResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::acknowledgeIncomingGsmSmsWithPdu(int32_t serial, bool success, const hidl_string& ackPdu)
{
    _messaging->acknowledgeIncomingGsmSmsWithPdu(serial, success, ackPdu);

    return Void();
}

Return<void> Radio::sendEnvelopeWithStatus(int32_t serial, const hidl_string& contents)
{
    _sim->sendEnvelopeWithStatus(serial, contents);

    return Void();
}

Return<void> Radio::getVoiceRadioTechnology(int32_t serial)
{
    _network->getVoiceRadioTechnology(serial);

    return Void();
}

Return<void> Radio::getCellInfoList(int32_t serial)
{
    _network->getCellInfoList(serial);

    return Void();
}

Return<void> Radio::setCellInfoListRate(int32_t serial, int32_t rate)
{
    _network->setCellInfoListRate(serial, rate);

    return Void();
}

Return<void> Radio::setInitialAttachApn(int32_t serial, const V1_0::DataProfileInfo&, bool, bool)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setInitialAttachApnResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::getImsRegistrationState(int32_t serial)
{
    _network->getImsRegistrationState(serial);

    return Void();
}

Return<void> Radio::sendImsSms(int32_t serial, const V1_0::ImsSmsMessage& message)
{
    _messaging->sendImsSms(serial, toAidl(message));

    return Void();
}

Return<void> Radio::iccTransmitApduBasicChannel(int32_t serial, const V1_0::SimApdu& message)
{
    _sim->iccTransmitApduBasicChannel(serial, toAidl(message));

    return Void();
}

Return<void> Radio::iccOpenLogicalChannel(int32_t serial, const hidl_string& aid, int32_t p2)
{
    if (aid == "A00000015141434C00")
    {
        V1_0::RadioResponseInfo info = notSupported(serial);
        info.error = V1_0::RadioError::NO_SUCH_ELEMENT;

        if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
            r->iccOpenLogicalChannelResponse(info, -1, {}).isOk();

        return Void();
    }

    _sim->iccOpenLogicalChannel(serial, aid, p2);

    return Void();
}

Return<void> Radio::iccCloseLogicalChannel(int32_t serial, int32_t channelId)
{
    _sim->iccCloseLogicalChannel(serial, channelId);

    return Void();
}

Return<void> Radio::iccTransmitApduLogicalChannel(int32_t serial, const V1_0::SimApdu& message)
{
    _sim->iccTransmitApduLogicalChannel(serial, toAidl(message));

    return Void();
}

Return<void> Radio::nvReadItem(int32_t serial, V1_0::NvItem itemId)
{
    _modem->nvReadItem(serial, static_cast<modem::NvItem>(itemId));

    return Void();
}

Return<void> Radio::nvWriteItem(int32_t serial, const V1_0::NvWriteItem& item)
{
    modem::NvWriteItem out;
    out.itemId = static_cast<modem::NvItem>(item.itemId);
    out.value = item.value;
    _modem->nvWriteItem(serial, out);

    return Void();
}

Return<void> Radio::nvWriteCdmaPrl(int32_t serial, const hidl_vec<uint8_t>& prl)
{
    _modem->nvWriteCdmaPrl(serial, prl);

    return Void();
}

Return<void> Radio::nvResetConfig(int32_t serial, V1_0::ResetNvType resetType)
{
    _modem->nvResetConfig(serial, static_cast<modem::ResetNvType>(resetType));

    return Void();
}

Return<void> Radio::setUiccSubscription(int32_t serial, const V1_0::SelectUiccSub& uiccSub)
{
    sim::SelectUiccSub out;
    out.slot = uiccSub.slot;
    out.appIndex = uiccSub.appIndex;
    out.subType = static_cast<int32_t>(uiccSub.subType);
    out.actStatus = static_cast<int32_t>(uiccSub.actStatus);
    _sim->setUiccSubscription(serial, out);

    return Void();
}

Return<void> Radio::setDataAllowed(int32_t serial, bool allow)
{
    _data->setDataAllowed(serial, allow);

    return Void();
}

Return<void> Radio::getHardwareConfig(int32_t serial)
{
    _modem->getHardwareConfig(serial);

    return Void();
}

Return<void> Radio::requestIccSimAuthentication(int32_t serial, int32_t authContext, const hidl_string& authData,
                                                const hidl_string& aid)
{
    _sim->requestIccSimAuthentication(serial, authContext, authData, aid);

    return Void();
}

Return<void> Radio::setDataProfile(int32_t serial, const hidl_vec<V1_0::DataProfileInfo>&, bool)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setDataProfileResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::requestShutdown(int32_t serial)
{
    _modem->requestShutdown(serial);

    return Void();
}

Return<void> Radio::getRadioCapability(int32_t serial)
{
    _modem->getRadioCapability(serial);

    return Void();
}

Return<void> Radio::setRadioCapability(int32_t serial, const V1_0::RadioCapability& rc)
{
    _modem->setRadioCapability(serial, toAidl(rc));

    return Void();
}

Return<void> Radio::startLceService(int32_t serial, int32_t, bool)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->startLceServiceResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::stopLceService(int32_t serial)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->stopLceServiceResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::pullLceData(int32_t serial)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->pullLceDataResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::getModemActivityInfo(int32_t serial)
{
    _modem->getModemActivityInfo(serial);

    return Void();
}

Return<void> Radio::setAllowedCarriers(int32_t serial, bool, const V1_0::CarrierRestrictions&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setAllowedCarriersResponse(notSupported(serial), 0).isOk();

    return Void();
}

Return<void> Radio::getAllowedCarriers(int32_t serial)
{
    _sim->getAllowedCarriers(serial);

    return Void();
}

Return<void> Radio::sendDeviceState(int32_t serial, V1_0::DeviceStateType deviceStateType, bool state)
{
    _modem->sendDeviceState(serial, static_cast<modem::DeviceStateType>(deviceStateType), state);

    return Void();
}

Return<void> Radio::setIndicationFilter(int32_t serial, hidl_bitfield<V1_0::IndicationFilter> indicationFilter)
{
    return setIndicationFilter_1_5(serial, indicationFilter);
}

Return<void> Radio::setSimCardPower(int32_t serial, bool powerUp)
{
    return setSimCardPower_1_1(serial, powerUp ? V1_1::CardPowerState::POWER_UP : V1_1::CardPowerState::POWER_DOWN);
}

Return<void> Radio::setCarrierInfoForImsiEncryption(int32_t serial, const V1_1::ImsiEncryptionInfo& info)
{
    sim::ImsiEncryptionInfo out;
    out.mcc = info.mcc;
    out.mnc = info.mnc;
    out.carrierKey = info.carrierKey;
    out.keyIdentifier = info.keyIdentifier;
    out.expirationTime = info.expirationTime;
    out.keyType = 1;
    _sim->setCarrierInfoForImsiEncryption(serial, out);

    return Void();
}

Return<void> Radio::setSimCardPower_1_1(int32_t serial, V1_1::CardPowerState powerUp)
{
    _sim->setSimCardPower(serial, static_cast<sim::CardPowerState>(powerUp));

    return Void();
}

Return<void> Radio::startNetworkScan(int32_t serial, const V1_1::NetworkScanRequest&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->startNetworkScanResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::stopNetworkScan(int32_t serial)
{
    _network->stopNetworkScan(serial);

    return Void();
}

Return<void> Radio::startKeepalive(int32_t serial, const V1_1::KeepaliveRequest& keepalive)
{
    _data->startKeepalive(serial, toAidl(keepalive));

    return Void();
}

Return<void> Radio::stopKeepalive(int32_t serial, int32_t sessionHandle)
{
    _data->stopKeepalive(serial, sessionHandle);

    return Void();
}

Return<void> Radio::startNetworkScan_1_2(int32_t serial, const V1_2::NetworkScanRequest&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->startNetworkScanResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::setIndicationFilter_1_2(int32_t serial, hidl_bitfield<V1_2::IndicationFilter> indicationFilter)
{
    return setIndicationFilter_1_5(serial, indicationFilter);
}

Return<void> Radio::setSignalStrengthReportingCriteria(int32_t serial, int32_t, int32_t, const hidl_vec<int32_t>&,
                                                       V1_2::AccessNetwork)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setSignalStrengthReportingCriteriaResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::setLinkCapacityReportingCriteria(int32_t serial, int32_t, int32_t, int32_t,
                                                     const hidl_vec<int32_t>&, const hidl_vec<int32_t>&,
                                                     V1_2::AccessNetwork)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setLinkCapacityReportingCriteriaResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::setupDataCall_1_2(int32_t serial, V1_2::AccessNetwork, const V1_0::DataProfileInfo&, bool, bool,
                                      bool, V1_2::DataRequestReason, const hidl_vec<hidl_string>&,
                                      const hidl_vec<hidl_string>&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setupDataCallResponse(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::deactivateDataCall_1_2(int32_t serial, int32_t cid, V1_2::DataRequestReason reason)
{
    _data->deactivateDataCall(serial, cid, static_cast<data::DataRequestReason>(reason));

    return Void();
}

Return<void> Radio::setSystemSelectionChannels(int32_t serial, bool, const hidl_vec<V1_1::RadioAccessSpecifier>&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setSystemSelectionChannelsResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::enableModem(int32_t serial, bool on)
{
    _modem->enableModem(serial, on);

    return Void();
}

Return<void> Radio::getModemStackStatus(int32_t serial)
{
    _modem->getModemStackStatus(serial);

    return Void();
}

Return<void> Radio::setupDataCall_1_4(int32_t serial, V1_4::AccessNetwork, const V1_4::DataProfileInfo&, bool,
                                      V1_2::DataRequestReason, const hidl_vec<hidl_string>&,
                                      const hidl_vec<hidl_string>&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setupDataCallResponse_1_4(notSupported(serial), {}).isOk();

    return Void();
}

Return<void> Radio::setInitialAttachApn_1_4(int32_t serial, const V1_4::DataProfileInfo&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setInitialAttachApnResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::setDataProfile_1_4(int32_t serial, const hidl_vec<V1_4::DataProfileInfo>&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->setDataProfileResponse(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::emergencyDial(int32_t serial, const V1_0::Dial& dialInfo,
                                  hidl_bitfield<V1_4::EmergencyServiceCategory> categories,
                                  const hidl_vec<hidl_string>& urns, V1_4::EmergencyCallRouting routing,
                                  bool hasKnownUserIntentEmergency, bool isTesting)
{
    _voice->emergencyDial(serial, toAidl(dialInfo), categories, toAidl(urns),
                          static_cast<voice::EmergencyCallRouting>(routing), hasKnownUserIntentEmergency, isTesting);

    return Void();
}

Return<void> Radio::startNetworkScan_1_4(int32_t serial, const V1_2::NetworkScanRequest&)
{
    if (sp<V1_5::IRadioResponse> r = response(); r != nullptr)
        r->startNetworkScanResponse_1_4(notSupported(serial)).isOk();

    return Void();
}

Return<void> Radio::getPreferredNetworkTypeBitmap(int32_t serial)
{
    _network->getAllowedNetworkTypesBitmap(serial);

    return Void();
}

Return<void> Radio::setPreferredNetworkTypeBitmap(int32_t serial,
                                                  hidl_bitfield<V1_4::RadioAccessFamily> networkTypeBitmap)
{
    _network->setAllowedNetworkTypesBitmap(serial, networkTypeBitmap);

    return Void();
}

Return<void> Radio::setAllowedCarriers_1_4(int32_t serial, const V1_4::CarrierRestrictionsWithPriority& carriers,
                                           V1_4::SimLockMultiSimPolicy multiSimPolicy)
{
    _sim->setAllowedCarriers(serial, toAidl(carriers), static_cast<sim::SimLockMultiSimPolicy>(multiSimPolicy));

    return Void();
}

Return<void> Radio::getAllowedCarriers_1_4(int32_t serial)
{
    _sim->getAllowedCarriers(serial);

    return Void();
}

Return<void> Radio::getSignalStrength_1_4(int32_t serial)
{
    _network->getSignalStrength(serial);

    return Void();
}

Return<void> Radio::setSignalStrengthReportingCriteria_1_5(int32_t serial,
                                                           const V1_5::SignalThresholdInfo& signalThresholdInfo,
                                                           V1_5::AccessNetwork accessNetwork)
{
    _network->setSignalStrengthReportingCriteria(serial, {toAidl(signalThresholdInfo, accessNetwork)});

    return Void();
}

Return<void> Radio::setLinkCapacityReportingCriteria_1_5(int32_t serial, int32_t hysteresisMs, int32_t hysteresisDlKbps,
                                                         int32_t hysteresisUlKbps,
                                                         const hidl_vec<int32_t>& thresholdsDownlinkKbps,
                                                         const hidl_vec<int32_t>& thresholdsUplinkKbps,
                                                         V1_5::AccessNetwork accessNetwork)
{
    _network->setLinkCapacityReportingCriteria(serial, hysteresisMs, hysteresisDlKbps, hysteresisUlKbps,
                                               thresholdsDownlinkKbps, thresholdsUplinkKbps,
                                               static_cast<hw::AccessNetwork>(accessNetwork));

    return Void();
}

Return<void> Radio::enableUiccApplications(int32_t serial, bool enable)
{
    _sim->enableUiccApplications(serial, enable);

    return Void();
}

Return<void> Radio::areUiccApplicationsEnabled(int32_t serial)
{
    _sim->areUiccApplicationsEnabled(serial);

    return Void();
}

Return<void> Radio::setSystemSelectionChannels_1_5(int32_t serial, bool specifyChannels,
                                                   const hidl_vec<V1_5::RadioAccessSpecifier>& specifiers)
{
    _network->setSystemSelectionChannels(
        serial, specifyChannels,
        mapVec<network::RadioAccessSpecifier>(specifiers,
                                              [](const V1_5::RadioAccessSpecifier& in) { return toAidl(in); }));

    return Void();
}

Return<void> Radio::startNetworkScan_1_5(int32_t serial, const V1_5::NetworkScanRequest& request)
{
    _network->startNetworkScan(serial, toAidl(request));

    return Void();
}

Return<void> Radio::setupDataCall_1_5(int32_t serial, V1_5::AccessNetwork accessNetwork,
                                      const V1_5::DataProfileInfo& dataProfileInfo, bool roamingAllowed,
                                      V1_2::DataRequestReason reason, const hidl_vec<V1_5::LinkAddress>& addresses,
                                      const hidl_vec<hidl_string>& dnses)
{
    _data->setupDataCall(serial, static_cast<hw::AccessNetwork>(accessNetwork), toAidl(dataProfileInfo), roamingAllowed,
                         static_cast<data::DataRequestReason>(reason),
                         mapVec<data::LinkAddress>(addresses, [](const V1_5::LinkAddress& in) { return toAidl(in); }),
                         toAidl(dnses), -1, nullptr, false);

    return Void();
}

Return<void> Radio::setInitialAttachApn_1_5(int32_t serial, const V1_5::DataProfileInfo& dataProfileInfo)
{
    _data->setInitialAttachApn(serial, std::make_unique<data::DataProfileInfo>(toAidl(dataProfileInfo)));

    return Void();
}

Return<void> Radio::setDataProfile_1_5(int32_t serial, const hidl_vec<V1_5::DataProfileInfo>& profiles)
{
    _data->setDataProfile(
        serial, mapVec<data::DataProfileInfo>(profiles, [](const V1_5::DataProfileInfo& in) { return toAidl(in); }));

    return Void();
}

Return<void> Radio::setRadioPower_1_5(int32_t serial, bool powerOn, bool forEmergencyCall,
                                      bool preferredForEmergencyCall)
{
    _modem->setRadioPower(serial, powerOn, forEmergencyCall, preferredForEmergencyCall);

    return Void();
}

Return<void> Radio::setIndicationFilter_1_5(int32_t serial, hidl_bitfield<V1_5::IndicationFilter> indicationFilter)
{
    _network->setIndicationFilter(serial, indicationFilter);

    return Void();
}

Return<void> Radio::getBarringInfo(int32_t serial)
{
    _network->getBarringInfo(serial);

    return Void();
}

Return<void> Radio::getVoiceRegistrationState_1_5(int32_t serial)
{
    _network->getVoiceRegistrationState(serial);

    return Void();
}

Return<void> Radio::getDataRegistrationState_1_5(int32_t serial)
{
    _network->getDataRegistrationState(serial);

    return Void();
}

Return<void> Radio::setNetworkSelectionModeManual_1_5(int32_t serial, const hidl_string& operatorNumeric,
                                                      V1_5::RadioAccessNetworks ran)
{
    hw::AccessNetwork network = hw::AccessNetwork::UNKNOWN;

    switch (ran)
    {
        case V1_5::RadioAccessNetworks::GERAN: network = hw::AccessNetwork::GERAN; break;
        case V1_5::RadioAccessNetworks::UTRAN: network = hw::AccessNetwork::UTRAN; break;
        case V1_5::RadioAccessNetworks::EUTRAN: network = hw::AccessNetwork::EUTRAN; break;
        case V1_5::RadioAccessNetworks::NGRAN: network = hw::AccessNetwork::NGRAN; break;
        case V1_5::RadioAccessNetworks::CDMA2000: network = hw::AccessNetwork::CDMA2000; break;
        default: break;
    }

    _network->setNetworkSelectionModeManual(serial, operatorNumeric, network);

    return Void();
}

Return<void> Radio::sendCdmaSmsExpectMore(int32_t serial, const V1_0::CdmaSmsMessage& sms)
{
    _messaging->sendCdmaSmsExpectMore(serial, toAidl(sms));

    return Void();
}

Return<void> Radio::supplySimDepersonalization(int32_t serial, V1_5::PersoSubstate persoType,
                                               const hidl_string& controlKey)
{
    _sim->supplySimDepersonalization(serial, static_cast<sim::PersoSubstate>(persoType), controlKey);

    return Void();
}
}
