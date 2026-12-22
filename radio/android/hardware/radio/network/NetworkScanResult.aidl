package android.hardware.radio.network;

parcelable NetworkScanResult {
  int status;
  android.hardware.radio.RadioError error;
  android.hardware.radio.network.CellInfo[] networkInfos;
}
