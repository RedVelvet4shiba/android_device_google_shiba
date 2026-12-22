package android.hardware.audio.core;

import android.hardware.audio.common.SinkMetadata;

parcelable OpenInputStreamArguments {
    int portConfigId;
    SinkMetadata sinkMetadata;
    long bufferSizeFrames;
}
