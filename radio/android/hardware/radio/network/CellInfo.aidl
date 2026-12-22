package android.hardware.radio.network;

parcelable CellInfo {
  boolean registered;
  android.hardware.radio.network.CellConnectionStatus connectionStatus;
  android.hardware.radio.network.CellInfoRatSpecificInfo ratSpecificInfo;
}
