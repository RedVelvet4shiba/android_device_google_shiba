package android.hardware.media.c2;

interface IGraphicBufferAllocator {
    android.hardware.media.c2.IGraphicBufferAllocatorAllocation allocate(in android.hardware.media.c2.IGraphicBufferAllocatorDescription desc);
    boolean deallocate(in long id);
    ParcelFileDescriptor getWaitableFd();
}
