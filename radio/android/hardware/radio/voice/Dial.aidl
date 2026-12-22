package android.hardware.radio.voice;

parcelable Dial {
  @utf8InCpp String address;
  int clir;
  android.hardware.radio.voice.UusInfo[] uusInfo;
}
