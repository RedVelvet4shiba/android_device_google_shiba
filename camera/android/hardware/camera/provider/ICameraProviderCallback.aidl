package android.hardware.camera.provider;

interface ICameraProviderCallback {
  void cameraDeviceStatusChange(@utf8InCpp String cameraDeviceName, int newStatus);
  void torchModeStatusChange(@utf8InCpp String cameraDeviceName, int newStatus);
  void physicalCameraDeviceStatusChange(@utf8InCpp String cameraDeviceName, @utf8InCpp String physicalCameraDeviceName, int newStatus);
}
