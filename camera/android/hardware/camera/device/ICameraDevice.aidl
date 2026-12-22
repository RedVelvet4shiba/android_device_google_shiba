package android.hardware.camera.device;

interface ICameraDevice {
  android.hardware.camera.device.CameraMetadata getCameraCharacteristics();
  android.hardware.camera.device.CameraMetadata getPhysicalCameraCharacteristics(in @utf8InCpp String physicalCameraId);
  android.hardware.camera.common.CameraResourceCost getResourceCost();
  boolean isStreamCombinationSupported(in android.hardware.camera.device.StreamConfiguration streams);
  android.hardware.camera.device.ICameraDeviceSession open(in android.hardware.camera.device.ICameraDeviceCallback callback);
  void openInjectionSession();
  void setTorchMode(boolean on);
}
