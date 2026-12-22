package android.hardware.radio.sim;

parcelable IccIoResult {
  int sw1;
  int sw2;
  @utf8InCpp String simResponse;
}
