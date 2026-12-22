package android.hardware.media.c2;

parcelable IComponentBlockPoolAllocator {
    int allocatorId;
    @nullable android.hardware.media.c2.IComponentGbAllocator gbAllocator;
    @nullable android.hardware.media.c2.IComponentPooledGbAllocator pooledGbAllocator;
}
