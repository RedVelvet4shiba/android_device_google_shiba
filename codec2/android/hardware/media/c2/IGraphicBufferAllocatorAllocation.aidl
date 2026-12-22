package android.hardware.media.c2;


parcelable IGraphicBufferAllocatorAllocation {
    android.hardware.HardwareBuffer buffer;
    @nullable ParcelFileDescriptor fence;
}
