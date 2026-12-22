package android.hardware.audio.core;

import android.hardware.audio.common.SinkMetadata;
import android.hardware.audio.core.IStreamCommon;

interface IStreamIn {
    IStreamCommon getStreamCommon();
    void getActiveMicrophones();
    void getMicrophoneDirection();
    void setMicrophoneDirection();
    void getMicrophoneFieldDimension();
    void setMicrophoneFieldDimension();
    void updateMetadata(in SinkMetadata sinkMetadata);
    float[] getHwGain();
    void setHwGain(in float[] channelGains);
}
