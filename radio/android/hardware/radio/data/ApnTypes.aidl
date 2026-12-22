package android.hardware.radio.data;

@Backing(type="int") enum ApnTypes {
  NONE = 0,
  DEFAULT = 1,
  MMS = 2,
  SUPL = 4,
  DUN = 8,
  HIPRI = 16,
  FOTA = 32,
  IMS = 64,
  CBS = 128,
  IA = 256,
  EMERGENCY = 512,
  MCX = 1024,
  XCAP = 2048,
  VSIM = 4096,
  BIP = 8192,
  ENTERPRISE = 16384,
  RCS = 32768,
}
