package android.hardware.radio.voice;

parcelable EmergencyNumber {
  @utf8InCpp String number;
  @utf8InCpp String mcc;
  @utf8InCpp String mnc;
  int categories;
  @utf8InCpp String[] urns;
  int sources;
}
