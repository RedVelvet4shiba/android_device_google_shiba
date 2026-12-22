package android.hardware.radio.voice;

@Backing(type="int") enum CdmaOtaProvisionStatus {
  SPL_UNLOCKED = 0,
  SPC_RETRIES_EXCEEDED = 1,
  A_KEY_EXCHANGED = 2,
  SSD_UPDATED = 3,
  NAM_DOWNLOADED = 4,
  MDN_DOWNLOADED = 5,
  IMSI_DOWNLOADED = 6,
  PRL_DOWNLOADED = 7,
  COMMITTED = 8,
  OTAPA_STARTED = 9,
  OTAPA_STOPPED = 10,
  OTAPA_ABORTED = 11,
}
