package android.hardware.radio;

@Backing(type="int") enum RadioResponseType {
  SOLICITED = 0,
  SOLICITED_ACK = 1,
  SOLICITED_ACK_EXP = 2,
}
