package android.hardware.radio.sim;

parcelable SimApdu {
  int sessionId;
  int cla;
  int instruction;
  int p1;
  int p2;
  int p3;
  @utf8InCpp String data;
  boolean isEs10 = false;
}
