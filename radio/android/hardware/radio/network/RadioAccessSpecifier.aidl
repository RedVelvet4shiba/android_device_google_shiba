package android.hardware.radio.network;

parcelable RadioAccessSpecifier {
  android.hardware.radio.AccessNetwork accessNetwork;
  android.hardware.radio.network.RadioAccessSpecifierBands bands;
  int[] channels;
}
