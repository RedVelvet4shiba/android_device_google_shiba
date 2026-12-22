package android.hardware.radio.network;

parcelable CellIdentityCdma {
  int networkId;
  int systemId;
  int baseStationId;
  int longitude;
  int latitude;
  android.hardware.radio.network.OperatorInfo operatorNames;
}
