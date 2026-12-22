package android.hardware.radio.voice;

parcelable CdmaNumberInfoRecord {
  @utf8InCpp String number;
  byte numberType;
  byte numberPlan;
  byte pi;
  byte si;
}
