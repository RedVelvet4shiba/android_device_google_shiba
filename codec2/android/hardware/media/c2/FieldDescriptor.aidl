package android.hardware.media.c2;

parcelable FieldDescriptor {
    android.hardware.media.c2.FieldId fieldId;
    int type;
    int structIndex;
    int extent;
    @utf8InCpp String name;
    android.hardware.media.c2.FieldDescriptorNamedValue[] namedValues;
}
