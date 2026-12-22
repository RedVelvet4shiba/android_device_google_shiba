package android.hardware.radio.data;

parcelable QosFilter {
  @utf8InCpp String[] localAddresses;
  @utf8InCpp String[] remoteAddresses;
  @nullable android.hardware.radio.data.PortRange localPort;
  @nullable android.hardware.radio.data.PortRange remotePort;
  byte protocol;
  android.hardware.radio.data.QosFilterTypeOfService tos;
  android.hardware.radio.data.QosFilterIpv6FlowLabel flowLabel;
  android.hardware.radio.data.QosFilterIpsecSpi spi;
  byte direction;
  int precedence;
}
