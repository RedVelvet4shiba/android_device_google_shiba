package android.media.audio.common;

import android.media.audio.common.AudioChannelLayout;

parcelable AudioGain {
    int mode;
    AudioChannelLayout channelMask;
    int minValue;
    int maxValue;
    int defaultValue;
    int stepValue;
    int minRampMs;
    int maxRampMs;
    boolean useForVolume;
}
