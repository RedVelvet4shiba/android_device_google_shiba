package android.hardware.radio.data;

parcelable DataProfileInfo {
  int profileId;
  @utf8InCpp String apn;
  android.hardware.radio.data.PdpProtocolType protocol;
  android.hardware.radio.data.PdpProtocolType roamingProtocol;
  android.hardware.radio.data.ApnAuthType authType;
  @utf8InCpp String user;
  @utf8InCpp String password;
  int type;
  int maxConnsTime;
  int maxConns;
  int waitTime;
  boolean enabled;
  int supportedApnTypesBitmap;
  int bearerBitmap;
  int mtuV4;
  int mtuV6;
  boolean preferred;
  boolean persistent;
  boolean alwaysOn;
  android.hardware.radio.data.TrafficDescriptor trafficDescriptor;
  int infrastructureBitmap;
}
