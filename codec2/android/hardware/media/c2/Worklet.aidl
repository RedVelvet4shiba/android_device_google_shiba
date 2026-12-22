package android.hardware.media.c2;

parcelable Worklet {
    int componentId;
    byte[] tunings;
    android.hardware.media.c2.SettingResult[] failures;
    android.hardware.media.c2.FrameData output;
}
