package android.hardware.radio.network;

parcelable EmergencyRegResult {
  android.hardware.radio.AccessNetwork accessNetwork;
  android.hardware.radio.network.RegState regState;
  android.hardware.radio.network.Domain emcDomain;
  boolean isVopsSupported;
  boolean isEmcBearerSupported;
  byte nwProvidedEmc;
  byte nwProvidedEmf;
  @utf8InCpp String mcc = "";
  @utf8InCpp String mnc = "";
}
