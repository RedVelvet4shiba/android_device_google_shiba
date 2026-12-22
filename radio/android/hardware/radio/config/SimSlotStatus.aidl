package android.hardware.radio.config;

parcelable SimSlotStatus {
  int cardState;
  @utf8InCpp String atr;
  @utf8InCpp String eid;
  android.hardware.radio.config.SimPortInfo[] portInfo;
  android.hardware.radio.config.MultipleEnabledProfilesMode supportedMepMode;
}
