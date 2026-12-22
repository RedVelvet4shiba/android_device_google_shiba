package android.hardware.camera.device;

interface ICameraDeviceCallback {
  void notify(in android.hardware.camera.device.NotifyMsg[] msgs);
  void processCaptureResult(in android.hardware.camera.device.CaptureResult[] results);
  int requestStreamBuffers(in android.hardware.camera.device.BufferRequest[] bufReqs, out android.hardware.camera.device.StreamBufferRet[] buffers);
  void returnStreamBuffers(in android.hardware.camera.device.StreamBuffer[] buffers);
}
