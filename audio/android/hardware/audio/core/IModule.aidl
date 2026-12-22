package android.hardware.audio.core;

import android.hardware.audio.core.AudioPatch;
import android.hardware.audio.core.ITelephony;
import android.hardware.audio.core.AudioRoute;
import android.hardware.audio.core.OpenInputStreamArguments;
import android.hardware.audio.core.OpenInputStreamReturn;
import android.hardware.audio.core.OpenOutputStreamArguments;
import android.hardware.audio.core.OpenOutputStreamReturn;
import android.media.audio.common.AudioPort;
import android.media.audio.common.AudioPortConfig;

interface IModule {
    void setModuleDebug();
    ITelephony getTelephony();
    void getBluetooth();
    void getBluetoothA2dp();
    void getBluetoothLe();
    AudioPort connectExternalDevice(in AudioPort templateIdAndAdditionalData);
    void disconnectExternalDevice(int portId);
    AudioPatch[] getAudioPatches();
    AudioPort getAudioPort(int portId);
    AudioPortConfig[] getAudioPortConfigs();
    AudioPort[] getAudioPorts();
    AudioRoute[] getAudioRoutes();
    AudioRoute[] getAudioRoutesForAudioPort(int portId);
    OpenInputStreamReturn openInputStream(in OpenInputStreamArguments args);
    OpenOutputStreamReturn openOutputStream(in OpenOutputStreamArguments args);
    void getSupportedPlaybackRateFactors();
    AudioPatch setAudioPatch(in AudioPatch requested);
    boolean setAudioPortConfig(in AudioPortConfig requested, out AudioPortConfig suggested);
    void resetAudioPatch(int patchId);
    void resetAudioPortConfig(int portConfigId);
    boolean getMasterMute();
    void setMasterMute(boolean mute);
    float getMasterVolume();
    void setMasterVolume(float volume);
    boolean getMicMute();
    void setMicMute(boolean mute);
    void getMicrophones();
    void updateAudioMode(int mode);
    void updateScreenRotation(int rotation);
    void updateScreenState(boolean isTurnedOn);
}
