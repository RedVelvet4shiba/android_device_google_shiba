package android.hardware.radio.data;

parcelable RouteSelectionDescriptor {
  byte precedence;
  android.hardware.radio.data.PdpProtocolType sessionType;
  byte sscMode;
  android.hardware.radio.data.SliceInfo[] sliceInfo;
  @utf8InCpp String[] dnn;
}
