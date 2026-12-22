package android.hardware.radio;

parcelable RadioResponseInfoModem {
  android.hardware.radio.RadioResponseType type;
  int serial;
  android.hardware.radio.RadioError error;
  boolean isEnabled;
}
