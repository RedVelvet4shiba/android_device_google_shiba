package android.hardware.radio.sim;

parcelable IccIo {
  int command;
  int fileId;
  @utf8InCpp String path;
  int p1;
  int p2;
  int p3;
  @utf8InCpp String data;
  @utf8InCpp String pin2;
  @utf8InCpp String aid;
}
