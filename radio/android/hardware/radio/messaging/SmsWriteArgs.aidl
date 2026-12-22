package android.hardware.radio.messaging;

parcelable SmsWriteArgs {
  int status;
  @utf8InCpp String pdu;
  @utf8InCpp String smsc;
}
