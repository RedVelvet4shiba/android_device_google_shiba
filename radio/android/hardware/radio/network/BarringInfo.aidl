package android.hardware.radio.network;

parcelable BarringInfo {
  int serviceType;
  int barringType;
  @nullable android.hardware.radio.network.BarringTypeSpecificInfo barringTypeSpecificInfo;
}
