package android.hardware.radio.messaging;

parcelable CdmaSmsMessage {
  int teleserviceId;
  boolean isServicePresent;
  int serviceCategory;
  android.hardware.radio.messaging.CdmaSmsAddress address;
  android.hardware.radio.messaging.CdmaSmsSubaddress subAddress;
  byte[] bearerData;
}
