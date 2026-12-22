package android.hardware.camera.device;

parcelable StreamConfiguration {
  android.hardware.camera.device.Stream[] streams;
  int operationMode;
  android.hardware.camera.device.CameraMetadata sessionParams;
  int streamConfigCounter;
  boolean multiResolutionInputImage;
  long logId = 0;
}
