package android.hardware.radio.voice;

parcelable StkCcUnsolSsResult {
  int serviceType;
  int requestType;
  int teleserviceType;
  int serviceClass;
  android.hardware.radio.RadioError result;
  android.hardware.radio.voice.SsInfoData[] ssInfo;
  android.hardware.radio.voice.CfData[] cfData;
}
