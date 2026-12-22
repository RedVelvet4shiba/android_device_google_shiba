package android.hardware.radio.sim;

@Backing(type="byte") enum PbReceivedStatus {
  PB_RECEIVED_OK = 1,
  PB_RECEIVED_ERROR = 2,
  PB_RECEIVED_ABORT = 3,
  PB_RECEIVED_FINAL = 4,
}
