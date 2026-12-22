package android.hardware.radio.data;

parcelable EpsQos {
  int qci;
  android.hardware.radio.data.QosBandwidth downlink;
  android.hardware.radio.data.QosBandwidth uplink;
}
