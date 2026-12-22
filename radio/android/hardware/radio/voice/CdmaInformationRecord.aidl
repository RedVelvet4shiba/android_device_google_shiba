package android.hardware.radio.voice;

parcelable CdmaInformationRecord {
  int name;
  android.hardware.radio.voice.CdmaDisplayInfoRecord[] display;
  android.hardware.radio.voice.CdmaNumberInfoRecord[] number;
  android.hardware.radio.voice.CdmaSignalInfoRecord[] signal;
  android.hardware.radio.voice.CdmaRedirectingNumberInfoRecord[] redir;
  android.hardware.radio.voice.CdmaLineControlInfoRecord[] lineCtrl;
  android.hardware.radio.voice.CdmaT53ClirInfoRecord[] clir;
  android.hardware.radio.voice.CdmaT53AudioControlInfoRecord[] audioCtrl;
}
