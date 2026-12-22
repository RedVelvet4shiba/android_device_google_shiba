package android.hardware.radio.network;

parcelable SecurityAlgorithmUpdate {
  android.hardware.radio.network.ConnectionEvent connectionEvent;
  android.hardware.radio.network.SecurityAlgorithm encryption;
  android.hardware.radio.network.SecurityAlgorithm integrity;
  boolean isUnprotectedEmergency;
}
