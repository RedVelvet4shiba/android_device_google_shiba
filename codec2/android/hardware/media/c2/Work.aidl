package android.hardware.media.c2;

parcelable Work {
    byte[] chainInfo;
    android.hardware.media.c2.FrameData input;
    android.hardware.media.c2.Worklet[] worklets;
    int workletsProcessed;
    android.hardware.media.c2.Status result;
}
