package android.hardware.radio.network;

parcelable CellularIdentifierDisclosure {
  @utf8InCpp String plmn;
  android.hardware.radio.network.CellularIdentifier identifier;
  android.hardware.radio.network.NasProtocolMessage protocolMessage;
  boolean isEmergency;
}
