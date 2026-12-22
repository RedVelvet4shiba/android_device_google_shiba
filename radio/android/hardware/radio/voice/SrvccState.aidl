package android.hardware.radio.voice;

@Backing(type="int") enum SrvccState {
  HANDOVER_STARTED = 0,
  HANDOVER_COMPLETED = 1,
  HANDOVER_FAILED = 2,
  HANDOVER_CANCELED = 3,
}
