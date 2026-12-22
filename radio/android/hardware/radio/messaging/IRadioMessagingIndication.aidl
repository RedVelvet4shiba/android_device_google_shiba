package android.hardware.radio.messaging;

interface IRadioMessagingIndication {
  oneway void cdmaNewSms(in android.hardware.radio.RadioIndicationType type, in android.hardware.radio.messaging.CdmaSmsMessage msg);
  oneway void cdmaRuimSmsStorageFull(in android.hardware.radio.RadioIndicationType type);
  oneway void newBroadcastSms(in android.hardware.radio.RadioIndicationType type, in byte[] data);
  oneway void newSms(in android.hardware.radio.RadioIndicationType type, in byte[] pdu);
  oneway void newSmsOnSim(in android.hardware.radio.RadioIndicationType type, in int recordNumber);
  oneway void newSmsStatusReport(in android.hardware.radio.RadioIndicationType type, in byte[] pdu);
  oneway void simSmsStorageFull(in android.hardware.radio.RadioIndicationType type);
}
