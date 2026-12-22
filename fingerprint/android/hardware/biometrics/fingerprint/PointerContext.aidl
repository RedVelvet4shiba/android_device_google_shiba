package android.hardware.biometrics.fingerprint;

parcelable PointerContext {
    int pointerId;
    float x;
    float y;
    float minor;
    float major;
    float orientation;
    boolean isAod;
    long time;
    long gestureStart;
}
