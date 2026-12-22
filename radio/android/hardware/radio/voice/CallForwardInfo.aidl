package android.hardware.radio.voice;

parcelable CallForwardInfo {
  int status;
  int reason;
  int serviceClass;
  int toa;
  @utf8InCpp String number;
  int timeSeconds;
}
