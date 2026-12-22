package android.hardware.radio.voice;

parcelable Call {
  int state;
  int index;
  int toa;
  boolean isMpty;
  boolean isMT;
  byte als;
  boolean isVoice;
  boolean isVoicePrivacy;
  @utf8InCpp String number;
  int numberPresentation;
  @utf8InCpp String name;
  int namePresentation;
  android.hardware.radio.voice.UusInfo[] uusInfo;
  android.hardware.radio.voice.AudioQuality audioQuality;
  @utf8InCpp String forwardedNumber;
}
