package android.hardware.media.bufferpool2;

parcelable BufferStatusMessage {
    long transactionId;
    int bufferId;
    int status;
    long connectionId;
    long targetConnectionId;
    long timestampUs;
}
