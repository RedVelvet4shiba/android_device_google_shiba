package android.hardware.radio.voice;

parcelable CdmaCallWaiting {
  @utf8InCpp String number;
  int numberPresentation;
  @utf8InCpp String name;
  android.hardware.radio.voice.CdmaSignalInfoRecord signalInfoRecord;
  int numberType;
  int numberPlan;
}
