package android.media.audio.common;

import android.media.audio.common.AudioChannelLayout;

parcelable AudioGainConfig {
    int index;
    int mode;
    AudioChannelLayout channelMask;
    int[] values;
    int rampDurationMs;
}
