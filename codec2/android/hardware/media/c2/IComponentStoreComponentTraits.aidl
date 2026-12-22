package android.hardware.media.c2;

parcelable IComponentStoreComponentTraits {
    @utf8InCpp String name;
    int domain;
    int kind;
    int rank;
    @utf8InCpp String mediaType;
    @utf8InCpp String[] aliases;
}
