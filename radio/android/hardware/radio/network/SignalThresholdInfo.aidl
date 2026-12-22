package android.hardware.radio.network;

parcelable SignalThresholdInfo {
  int signalMeasurement;
  int hysteresisMs;
  int hysteresisDb;
  int[] thresholds;
  boolean isEnabled;
  android.hardware.radio.AccessNetwork ran;
}
