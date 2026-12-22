package android.hardware.sensors;

@VintfStability
parcelable SensorInfo {
    int sensorHandle;
    @utf8InCpp String name;
    @utf8InCpp String vendor;
    int version;
    int type;
    @utf8InCpp String typeAsString;
    float maxRange;
    float resolution;
    float power;
    int minDelayUs;
    int fifoReservedEventCount;
    int fifoMaxEventCount;
    @utf8InCpp String requiredPermission;
    int maxDelayUs;
    int flags;
}
