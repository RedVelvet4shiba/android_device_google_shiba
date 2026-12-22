package android.hardware.camera.device;

interface ICameraDeviceSession {
  void close();
  android.hardware.camera.device.HalStream[] configureStreams(in android.hardware.camera.device.StreamConfiguration requestedConfiguration);
  android.hardware.camera.device.CameraMetadata constructDefaultRequestSettings(in int type);
  void flush();
  android.hardware.common.fmq.MQDescriptor getCaptureRequestMetadataQueue();
  android.hardware.common.fmq.MQDescriptor getCaptureResultMetadataQueue();
  boolean isReconfigurationRequired(in android.hardware.camera.device.CameraMetadata oldSessionParams, in android.hardware.camera.device.CameraMetadata newSessionParams);
  int processCaptureRequest(in android.hardware.camera.device.CaptureRequest[] requests, in android.hardware.camera.device.BufferCache[] cachesToRemove);
  oneway void signalStreamFlush(in int[] streamIds, in int streamConfigCounter);
}
