package android.hardware.audio.core;

import android.hardware.audio.core.TelecomConfig;

interface ITelephony {
    int[] getSupportedAudioModes();
    void switchAudioMode(int mode);
    TelecomConfig setTelecomConfig(in TelecomConfig config);
}
