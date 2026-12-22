package android.hardware.sensors;

import android.hardware.sensors.SensorInfo;

@VintfStability
interface ISensorsCallback {
    void onDynamicSensorsConnected(in SensorInfo[] sensorInfos);
    void onDynamicSensorsDisconnected(in int[] sensorHandles);
}
