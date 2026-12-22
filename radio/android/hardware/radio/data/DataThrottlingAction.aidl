package android.hardware.radio.data;

@Backing(type="byte") enum DataThrottlingAction {
  NO_DATA_THROTTLING = 0,
  THROTTLE_SECONDARY_CARRIER = 1,
  THROTTLE_ANCHOR_CARRIER = 2,
  HOLD = 3,
}
