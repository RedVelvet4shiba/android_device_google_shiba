package android.hardware.radio.network;

parcelable PhysicalChannelConfig {
  android.hardware.radio.network.CellConnectionStatus status;
  android.hardware.radio.RadioTechnology rat;
  int downlinkChannelNumber;
  int uplinkChannelNumber;
  int cellBandwidthDownlinkKhz;
  int cellBandwidthUplinkKhz;
  int[] contextIds;
  int physicalCellId;
  android.hardware.radio.network.PhysicalChannelConfigBand band;
}
