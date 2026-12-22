package android.hardware.drm;

parcelable DrmMetric {
    @utf8InCpp String name;
    android.hardware.drm.DrmMetricNamedValue[] attributes;
    android.hardware.drm.DrmMetricNamedValue[] values;
}
