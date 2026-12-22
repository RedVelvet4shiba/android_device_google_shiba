package android.hardware.radio.sim;

parcelable CarrierRestrictions {
  android.hardware.radio.sim.Carrier[] allowedCarriers;
  android.hardware.radio.sim.Carrier[] excludedCarriers;
  boolean allowedCarriersPrioritized;
  android.hardware.radio.sim.CarrierRestrictionsCarrierRestrictionStatus status;
  android.hardware.radio.sim.CarrierInfo[] allowedCarrierInfoList = {};
  android.hardware.radio.sim.CarrierInfo[] excludedCarrierInfoList = {};
}
