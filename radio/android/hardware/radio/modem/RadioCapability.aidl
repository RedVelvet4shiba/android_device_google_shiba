package android.hardware.radio.modem;

parcelable RadioCapability {
  int session;
  int phase;
  int raf;
  @utf8InCpp String logicalModemUuid;
  int status;
}
