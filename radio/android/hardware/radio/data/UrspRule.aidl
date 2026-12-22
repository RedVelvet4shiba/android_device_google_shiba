package android.hardware.radio.data;

parcelable UrspRule {
  int precedence;
  android.hardware.radio.data.TrafficDescriptor[] trafficDescriptors;
  android.hardware.radio.data.RouteSelectionDescriptor[] routeSelectionDescriptor;
}
