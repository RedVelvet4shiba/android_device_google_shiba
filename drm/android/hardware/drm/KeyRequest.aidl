package android.hardware.drm;

parcelable KeyRequest {
    byte[] request;
    int requestType;
    @utf8InCpp String defaultUrl;
}
