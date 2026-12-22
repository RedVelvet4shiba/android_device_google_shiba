package android.hardware.radio.voice;

@Backing(type="int") enum UssdModeType {
  NOTIFY = 0,
  REQUEST = 1,
  NW_RELEASE = 2,
  LOCAL_CLIENT = 3,
  NOT_SUPPORTED = 4,
  NW_TIMEOUT = 5,
}
