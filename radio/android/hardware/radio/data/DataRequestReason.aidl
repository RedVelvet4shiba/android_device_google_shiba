package android.hardware.radio.data;

@Backing(type="int") enum DataRequestReason {
  NORMAL = 1,
  SHUTDOWN = 2,
  HANDOVER = 3,
}
