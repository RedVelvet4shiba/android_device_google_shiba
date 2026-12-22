package android.hardware.audio.core;

parcelable AudioRoute {
    int[] sourcePortIds;
    int sinkPortId;
    boolean isExclusive;
}
