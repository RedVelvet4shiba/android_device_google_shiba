package android.hardware.radio.data;

parcelable PcoDataInfo {
  int cid;
  @utf8InCpp String bearerProto;
  int pcoId;
  byte[] contents;
}
