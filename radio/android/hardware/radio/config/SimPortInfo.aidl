package android.hardware.radio.config;

parcelable SimPortInfo {
  @utf8InCpp String iccId;
  int logicalSlotId;
  boolean portActive;
}
