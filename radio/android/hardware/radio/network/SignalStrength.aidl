package android.hardware.radio.network;

parcelable SignalStrength {
  android.hardware.radio.network.GsmSignalStrength gsm;
  android.hardware.radio.network.CdmaSignalStrength cdma;
  android.hardware.radio.network.EvdoSignalStrength evdo;
  android.hardware.radio.network.LteSignalStrength lte;
  android.hardware.radio.network.TdscdmaSignalStrength tdscdma;
  android.hardware.radio.network.WcdmaSignalStrength wcdma;
  android.hardware.radio.network.NrSignalStrength nr;
}
