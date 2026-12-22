package android.hardware.audio.core;

import android.hardware.audio.common.SourceMetadata;
import android.hardware.audio.core.IStreamCommon;

interface IStreamOut {
    IStreamCommon getStreamCommon();
    void updateMetadata(in SourceMetadata sourceMetadata);
    void updateOffloadMetadata();
    float[] getHwVolume();
    void setHwVolume(in float[] channelVolumes);
}
