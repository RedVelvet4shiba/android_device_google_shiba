package android.hardware.camera.device;

parcelable PhysicalCameraSetting {
  long fmqSettingsSize;
  @utf8InCpp String physicalCameraId;
  android.hardware.camera.device.CameraMetadata settings;
}
