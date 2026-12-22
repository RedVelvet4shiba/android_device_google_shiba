package android.hardware.drm;

parcelable DecryptArgs {
    boolean secure;
    byte[] keyId;
    byte[] iv;
    int mode;
    android.hardware.drm.Pattern pattern;
    android.hardware.drm.SubSample[] subSamples;
    android.hardware.drm.SharedBuffer source;
    long offset;
    android.hardware.drm.DestinationBuffer destination;
}
