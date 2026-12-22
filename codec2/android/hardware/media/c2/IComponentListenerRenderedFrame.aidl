package android.hardware.media.c2;

parcelable IComponentListenerRenderedFrame {
    long bufferQueueId;
    int slotId;
    long timestampNs;
}
