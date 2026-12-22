package android.hardware.radio.data;

parcelable SetupDataCallResult {
  android.hardware.radio.data.DataCallFailCause cause;
  long suggestedRetryTime;
  int cid;
  int active;
  android.hardware.radio.data.PdpProtocolType type;
  @utf8InCpp String ifname;
  android.hardware.radio.data.LinkAddress[] addresses;
  @utf8InCpp String[] dnses;
  @utf8InCpp String[] gateways;
  @utf8InCpp String[] pcscf;
  int mtuV4;
  int mtuV6;
  android.hardware.radio.data.Qos defaultQos;
  android.hardware.radio.data.QosSession[] qosSessions;
  byte handoverFailureMode;
  int pduSessionId;
  @nullable android.hardware.radio.data.SliceInfo sliceInfo;
  android.hardware.radio.data.TrafficDescriptor[] trafficDescriptors;
}
