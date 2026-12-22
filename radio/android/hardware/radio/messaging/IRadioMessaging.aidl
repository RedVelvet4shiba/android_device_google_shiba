package android.hardware.radio.messaging;

interface IRadioMessaging {
  oneway void acknowledgeIncomingGsmSmsWithPdu(in int serial, in boolean success, in @utf8InCpp String ackPdu);
  oneway void acknowledgeLastIncomingCdmaSms(in int serial, in android.hardware.radio.messaging.CdmaSmsAck smsAck);
  oneway void acknowledgeLastIncomingGsmSms(in int serial, in boolean success, in android.hardware.radio.messaging.SmsAcknowledgeFailCause cause);
  oneway void deleteSmsOnRuim(in int serial, in int index);
  oneway void deleteSmsOnSim(in int serial, in int index);
  oneway void getCdmaBroadcastConfig(in int serial);
  oneway void getGsmBroadcastConfig(in int serial);
  oneway void getSmscAddress(in int serial);
  oneway void reportSmsMemoryStatus(in int serial, in boolean available);
  oneway void responseAcknowledgement();
  oneway void sendCdmaSms(in int serial, in android.hardware.radio.messaging.CdmaSmsMessage sms);
  oneway void sendCdmaSmsExpectMore(in int serial, in android.hardware.radio.messaging.CdmaSmsMessage sms);
  oneway void sendImsSms(in int serial, in android.hardware.radio.messaging.ImsSmsMessage message);
  oneway void sendSms(in int serial, in android.hardware.radio.messaging.GsmSmsMessage message);
  oneway void sendSmsExpectMore(in int serial, in android.hardware.radio.messaging.GsmSmsMessage message);
  oneway void setCdmaBroadcastActivation(in int serial, in boolean activate);
  oneway void setCdmaBroadcastConfig(in int serial, in android.hardware.radio.messaging.CdmaBroadcastSmsConfigInfo[] configInfo);
  oneway void setGsmBroadcastActivation(in int serial, in boolean activate);
  oneway void setGsmBroadcastConfig(in int serial, in android.hardware.radio.messaging.GsmBroadcastSmsConfigInfo[] configInfo);
  oneway void setResponseFunctions(in android.hardware.radio.messaging.IRadioMessagingResponse radioMessagingResponse, in android.hardware.radio.messaging.IRadioMessagingIndication radioMessagingIndication);
  oneway void setSmscAddress(in int serial, in @utf8InCpp String smsc);
  oneway void writeSmsToRuim(in int serial, in android.hardware.radio.messaging.CdmaSmsWriteArgs cdmaSms);
  oneway void writeSmsToSim(in int serial, in android.hardware.radio.messaging.SmsWriteArgs smsWriteArgs);
}
