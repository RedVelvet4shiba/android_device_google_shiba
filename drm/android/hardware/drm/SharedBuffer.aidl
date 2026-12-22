package android.hardware.drm;


parcelable SharedBuffer {
    int bufferId;
    long offset;
    long size;
    android.hardware.common.NativeHandle handle;
}
