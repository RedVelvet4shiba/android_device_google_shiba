package android.hardware.sensors;

import android.hardware.common.NativeHandle;

parcelable SharedMemInfo {
    int type;
    int format;
    int size;
    NativeHandle memoryHandle;
}
