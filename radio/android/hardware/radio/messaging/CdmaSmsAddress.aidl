package android.hardware.radio.messaging;

parcelable CdmaSmsAddress {
  int digitMode;
  boolean isNumberModeDataNetwork;
  int numberType;
  int numberPlan;
  byte[] digits;
}
