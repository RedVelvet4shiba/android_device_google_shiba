package android.hardware.radio.network;

@Backing(type="int") enum PhoneRestrictedState {
  NONE = 0,
  CS_EMERGENCY = 1,
  CS_NORMAL = 2,
  CS_ALL = 4,
  PS_ALL = 16,
}
