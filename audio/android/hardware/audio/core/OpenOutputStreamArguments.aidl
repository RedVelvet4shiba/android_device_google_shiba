package android.hardware.audio.core;

import android.hardware.audio.common.SourceMetadata;
import android.media.audio.common.AudioOffloadInfo;

parcelable OpenOutputStreamArguments {
    int portConfigId;
    SourceMetadata sourceMetadata;
    @nullable AudioOffloadInfo offloadInfo;
    long bufferSizeFrames;
    @nullable IBinder callback;
    @nullable IBinder eventCallback;
}
