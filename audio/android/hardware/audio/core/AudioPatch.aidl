package android.hardware.audio.core;

parcelable AudioPatch {
    int id;
    int[] sourcePortConfigIds;
    int[] sinkPortConfigIds;
    int minimumStreamBufferSizeFrames;
    int[] latenciesMs;
}
