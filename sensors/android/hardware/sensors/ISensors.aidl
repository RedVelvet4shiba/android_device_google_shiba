package android.hardware.sensors;

import android.hardware.common.fmq.MQDescriptor;
import android.hardware.sensors.ISensorsCallback;
import android.hardware.sensors.SensorInfo;
import android.hardware.sensors.SharedMemInfo;

interface ISensors {
    void activate(in int sensorHandle, in boolean enabled);
    void batch(in int sensorHandle, in long samplingPeriodNs, in long maxReportLatencyNs);
    int configDirectReport(in int sensorHandle, in int channelHandle, in int rate);
    void flush(in int sensorHandle);
    SensorInfo[] getSensorsList();
    void initialize(in MQDescriptor eventQueueDescriptor, in MQDescriptor wakeLockDescriptor, in ISensorsCallback sensorsCallback);
    void injectSensorData(in int unused);
    int registerDirectChannel(in SharedMemInfo mem);
    void setOperationMode(in int mode);
    void unregisterDirectChannel(in int channelHandle);
}
