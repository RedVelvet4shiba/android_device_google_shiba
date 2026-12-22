package android.hardware.radio.network;

parcelable CellIdentityTdscdma {
  @utf8InCpp String mcc;
  @utf8InCpp String mnc;
  int lac;
  int cid;
  int cpid;
  int uarfcn;
  android.hardware.radio.network.OperatorInfo operatorNames;
  @utf8InCpp String[] additionalPlmns;
  @nullable android.hardware.radio.network.ClosedSubscriberGroupInfo csgInfo;
}
