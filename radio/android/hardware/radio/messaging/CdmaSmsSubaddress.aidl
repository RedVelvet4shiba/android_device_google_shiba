package android.hardware.radio.messaging;

parcelable CdmaSmsSubaddress {
  int subaddressType;
  boolean odd;
  byte[] digits;
}
