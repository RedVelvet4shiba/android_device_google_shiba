package android.hardware.camera.device;

parcelable Stream {
  int id;
  int streamType;
  int width;
  int height;
  int format;
  long usage;
  int dataSpace;
  int rotation;
  @utf8InCpp String physicalCameraId;
  int bufferSize;
  int groupId;
  int[] sensorPixelModesUsed;
  long dynamicRangeProfile;
  long useCase;
  int colorSpace;
}
