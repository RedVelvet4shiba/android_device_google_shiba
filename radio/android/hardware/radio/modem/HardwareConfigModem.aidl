package android.hardware.radio.modem;

parcelable HardwareConfigModem {
  int rilModel;
  android.hardware.radio.RadioTechnology rat;
  int maxVoiceCalls;
  int maxDataCalls;
  int maxStandby;
}
