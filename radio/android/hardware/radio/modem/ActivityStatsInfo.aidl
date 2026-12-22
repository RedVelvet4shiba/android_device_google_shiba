package android.hardware.radio.modem;

parcelable ActivityStatsInfo {
  int sleepModeTimeMs;
  int idleModeTimeMs;
  android.hardware.radio.modem.ActivityStatsTechSpecificInfo[] techSpecificInfo;
}
