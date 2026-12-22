package android.hardware.radio.config;

parcelable PhoneCapability {
  byte maxActiveData;
  byte maxActiveInternetData;
  boolean isInternetLingeringSupported;
  byte[] logicalModemIds;
  byte maxActiveVoice;
}
