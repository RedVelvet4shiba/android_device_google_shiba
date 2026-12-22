package android.hardware.radio.network;

@Backing(type="int") enum IndicationFilter {
  NONE = 0,
  ALL = -1,
  SIGNAL_STRENGTH = 1,
  FULL_NETWORK_STATE = 2,
  DATA_CALL_DORMANCY_CHANGED = 4,
  LINK_CAPACITY_ESTIMATE = 8,
  PHYSICAL_CHANNEL_CONFIG = 16,
  REGISTRATION_FAILURE = 32,
  BARRING_INFO = 64,
}
