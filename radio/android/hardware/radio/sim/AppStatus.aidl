package android.hardware.radio.sim;

parcelable AppStatus {
  int appType;
  int appState;
  android.hardware.radio.sim.PersoSubstate persoSubstate;
  @utf8InCpp String aidPtr;
  @utf8InCpp String appLabelPtr;
  boolean pin1Replaced;
  android.hardware.radio.sim.PinState pin1;
  android.hardware.radio.sim.PinState pin2;
}
