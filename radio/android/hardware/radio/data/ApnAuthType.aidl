package android.hardware.radio.data;

@Backing(type="int") enum ApnAuthType {
  NO_PAP_NO_CHAP = 0,
  PAP_NO_CHAP = 1,
  NO_PAP_CHAP = 2,
  PAP_CHAP = 3,
}
