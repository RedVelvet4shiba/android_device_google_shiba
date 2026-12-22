package android.hardware.radio.sim;

parcelable ImsiEncryptionInfo {
  @utf8InCpp String mcc;
  @utf8InCpp String mnc;
  byte[] carrierKey;
  @utf8InCpp String keyIdentifier;
  long expirationTime;
  byte keyType;
}
