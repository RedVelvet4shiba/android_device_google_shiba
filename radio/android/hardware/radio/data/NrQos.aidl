package android.hardware.radio.data;

parcelable NrQos {
  int fiveQi;
  android.hardware.radio.data.QosBandwidth downlink;
  android.hardware.radio.data.QosBandwidth uplink;
  byte qfi;
  char averagingWindowMs;
  int averagingWindowMillis;
}
