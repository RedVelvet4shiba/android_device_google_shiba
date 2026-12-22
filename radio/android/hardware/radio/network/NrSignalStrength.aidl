package android.hardware.radio.network;

parcelable NrSignalStrength {
  int ssRsrp;
  int ssRsrq;
  int ssSinr;
  int csiRsrp;
  int csiRsrq;
  int csiSinr;
  int csiCqiTableIndex;
  byte[] csiCqiReport;
  int timingAdvance = 0x7FFFFFFF;
}
