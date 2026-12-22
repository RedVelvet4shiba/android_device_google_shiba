package android.hardware.drm;

parcelable SupportedContentType {
    @utf8InCpp String mime;
    int minLevel;
    int maxLevel;
}
