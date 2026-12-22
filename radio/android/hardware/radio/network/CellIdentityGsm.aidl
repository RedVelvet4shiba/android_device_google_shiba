package android.hardware.radio.network;

parcelable CellIdentityGsm {
  @utf8InCpp String mcc;
  @utf8InCpp String mnc;
  int lac;
  int cid;
  int arfcn;
  byte bsic;
  android.hardware.radio.network.OperatorInfo operatorNames;
  @utf8InCpp String[] additionalPlmns;
}
