package android.hardware.radio.data;

@Backing(type="int") enum PdpProtocolType {
  UNKNOWN = -1,
  IP = 0,
  IPV6 = 1,
  IPV4V6 = 2,
  PPP = 3,
  NON_IP = 4,
  UNSTRUCTURED = 5,
}
