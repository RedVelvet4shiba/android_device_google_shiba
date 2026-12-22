package android.hardware.media.c2;

parcelable IComponentPooledGbAllocator {
    ParcelFileDescriptor waitableFd;
    long receiverId;
    android.hardware.media.c2.IPooledGraphicBufferAllocator ipgba;
}
