package android.hardware.camera.device;

parcelable HalStream {
  int id;
  int overrideFormat;
  long producerUsage;
  long consumerUsage;
  int maxBuffers;
  int overrideDataSpace;
  @utf8InCpp String physicalCameraId;
  boolean supportOffline;
  boolean enableHalBufferManager;
}
