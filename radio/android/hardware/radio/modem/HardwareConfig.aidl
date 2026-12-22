package android.hardware.radio.modem;

parcelable HardwareConfig {
  int type;
  @utf8InCpp String uuid;
  int state;
  android.hardware.radio.modem.HardwareConfigModem[] modem;
  android.hardware.radio.modem.HardwareConfigSim[] sim;
}
