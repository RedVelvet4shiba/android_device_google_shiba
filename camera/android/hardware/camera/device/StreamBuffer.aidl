package android.hardware.camera.device;

parcelable StreamBuffer {
  int streamId;
  long bufferId;
  android.hardware.common.NativeHandle buffer;
  int status;
  android.hardware.common.NativeHandle acquireFence;
  android.hardware.common.NativeHandle releaseFence;
}
