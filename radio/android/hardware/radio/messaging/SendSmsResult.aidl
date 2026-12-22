package android.hardware.radio.messaging;

parcelable SendSmsResult {
  int messageRef;
  @utf8InCpp String ackPDU;
  int errorCode;
}
