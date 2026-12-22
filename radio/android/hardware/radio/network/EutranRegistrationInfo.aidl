package android.hardware.radio.network;

parcelable EutranRegistrationInfo {
  android.hardware.radio.network.LteVopsInfo lteVopsInfo;
  android.hardware.radio.network.NrIndicators nrIndicators;
  android.hardware.radio.network.EutranRegistrationInfoAttachResultType lteAttachResultType;
  int extraInfo;
}
