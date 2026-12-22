package android.hardware.radio.sim;

parcelable Carrier {
  @utf8InCpp String mcc;
  @utf8InCpp String mnc;
  int matchType;
  @utf8InCpp String matchData;
}
