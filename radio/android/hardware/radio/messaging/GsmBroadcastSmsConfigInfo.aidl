package android.hardware.radio.messaging;

parcelable GsmBroadcastSmsConfigInfo {
  int fromServiceId;
  int toServiceId;
  int fromCodeScheme;
  int toCodeScheme;
  boolean selected;
}
