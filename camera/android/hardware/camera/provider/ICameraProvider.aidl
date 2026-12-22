package android.hardware.camera.provider;

interface ICameraProvider {
  void setCallback(android.hardware.camera.provider.ICameraProviderCallback callback);
  android.hardware.camera.common.VendorTagSection[] getVendorTags();
  @utf8InCpp String[] getCameraIdList();
  android.hardware.camera.device.ICameraDevice getCameraDeviceInterface(@utf8InCpp String cameraDeviceName);
  void notifyDeviceStateChange(long deviceState);
  android.hardware.camera.provider.ConcurrentCameraIdCombination[] getConcurrentCameraIds();
  boolean isConcurrentStreamCombinationSupported(in android.hardware.camera.provider.CameraIdAndStreamCombination[] configs);
}
