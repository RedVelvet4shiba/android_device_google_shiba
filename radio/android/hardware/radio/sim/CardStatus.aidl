package android.hardware.radio.sim;

parcelable CardStatus {
  int cardState;
  android.hardware.radio.sim.PinState universalPinState;
  int gsmUmtsSubscriptionAppIndex;
  int cdmaSubscriptionAppIndex;
  int imsSubscriptionAppIndex;
  android.hardware.radio.sim.AppStatus[] applications;
  @utf8InCpp String atr;
  @utf8InCpp String iccid;
  @utf8InCpp String eid;
  android.hardware.radio.config.SlotPortMapping slotMap;
  android.hardware.radio.config.MultipleEnabledProfilesMode supportedMepMode;
}
