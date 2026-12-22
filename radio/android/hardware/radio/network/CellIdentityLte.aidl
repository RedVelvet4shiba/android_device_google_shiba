package android.hardware.radio.network;

parcelable CellIdentityLte {
  @utf8InCpp String mcc;
  @utf8InCpp String mnc;
  int ci;
  int pci;
  int tac;
  int earfcn;
  android.hardware.radio.network.OperatorInfo operatorNames;
  int bandwidth;
  @utf8InCpp String[] additionalPlmns;
  @nullable android.hardware.radio.network.ClosedSubscriberGroupInfo csgInfo;
  android.hardware.radio.network.EutranBands[] bands;
}
