package android.hardware.drm;

parcelable LogMessage {
    long timeMs;
    int priority;
    @utf8InCpp String message;
}
