package android.hardware.audio.core;

import android.hardware.audio.core.StreamAudioBuffer;
import android.hardware.common.fmq.MQDescriptor;

parcelable StreamDescriptor {
    MQDescriptor command;
    MQDescriptor reply;
    int frameSizeBytes;
    long bufferSizeFrames;
    StreamAudioBuffer audio;
}
