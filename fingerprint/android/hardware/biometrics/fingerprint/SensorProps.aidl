package android.hardware.biometrics.fingerprint;

import android.hardware.biometrics.common.CommonProps;
import android.hardware.biometrics.fingerprint.SensorLocation;

parcelable SensorProps {
    CommonProps commonProps;
    byte sensorType;
    SensorLocation[] sensorLocations;
    boolean supportsNavigationGestures;
    boolean supportsDetectInteraction;
    boolean halHandlesDisplayTouches;
    boolean halControlsIllumination;
}
