package android.hardware.radio.data;

parcelable QosSession {
  int qosSessionId;
  android.hardware.radio.data.Qos qos;
  android.hardware.radio.data.QosFilter[] qosFilters;
}
