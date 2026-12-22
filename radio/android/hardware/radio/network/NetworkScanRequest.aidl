package android.hardware.radio.network;

parcelable NetworkScanRequest {
  int type;
  int interval;
  android.hardware.radio.network.RadioAccessSpecifier[] specifiers;
  int maxSearchTime;
  boolean incrementalResults;
  int incrementalResultsPeriodicity;
  @utf8InCpp String[] mccMncs;
}
