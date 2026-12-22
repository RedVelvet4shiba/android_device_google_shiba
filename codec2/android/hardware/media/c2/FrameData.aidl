package android.hardware.media.c2;

parcelable FrameData {
    int flags;
    android.hardware.media.c2.WorkOrdinal ordinal;
    android.hardware.media.c2.Buffer[] buffers;
    android.hardware.media.c2.Params configUpdate;
    android.hardware.media.c2.InfoBuffer[] infoBuffers;
}
