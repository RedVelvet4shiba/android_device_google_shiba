package android.hardware.radio.data;

parcelable KeepaliveRequest {
  int type;
  byte[] sourceAddress;
  int sourcePort;
  byte[] destinationAddress;
  int destinationPort;
  int maxKeepaliveIntervalMillis;
  int cid;
}
