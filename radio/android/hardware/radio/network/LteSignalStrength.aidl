package android.hardware.radio.network;

parcelable LteSignalStrength {
  int signalStrength;
  int rsrp;
  int rsrq;
  int rssnr;
  int cqi;
  int timingAdvance;
  int cqiTableIndex;
}
