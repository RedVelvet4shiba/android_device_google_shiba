package android.hardware.radio.network;

parcelable CellIdentityNr {
  @utf8InCpp String mcc;
  @utf8InCpp String mnc;
  long nci;
  int pci;
  int tac;
  int nrarfcn;
  android.hardware.radio.network.OperatorInfo operatorNames;
  @utf8InCpp String[] additionalPlmns;
  android.hardware.radio.network.NgranBands[] bands;
}
