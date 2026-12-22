package android.hardware.radio.messaging;

parcelable ImsSmsMessage {
  android.hardware.radio.RadioTechnologyFamily tech;
  boolean retry;
  int messageRef;
  android.hardware.radio.messaging.CdmaSmsMessage[] cdmaMessage;
  android.hardware.radio.messaging.GsmSmsMessage[] gsmMessage;
}
