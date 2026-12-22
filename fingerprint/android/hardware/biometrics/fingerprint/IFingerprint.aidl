package android.hardware.biometrics.fingerprint;

import android.hardware.biometrics.fingerprint.ISession;
import android.hardware.biometrics.fingerprint.ISessionCallback;
import android.hardware.biometrics.fingerprint.SensorProps;

interface IFingerprint {
    SensorProps[] getSensorProps();
    ISession createSession(in int sensorId, in int userId, in ISessionCallback cb);
}
