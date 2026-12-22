package android.hardware.camera.device;

parcelable PhysicalCameraMetadata {
  long fmqMetadataSize;
  @utf8InCpp String physicalCameraId;
  android.hardware.camera.device.CameraMetadata metadata;
}
