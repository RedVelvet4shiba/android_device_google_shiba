package android.media.audio.common;

import android.media.audio.common.AudioChannelLayout;
import android.media.audio.common.AudioFormatDescription;

parcelable AudioProfile {
    @utf8InCpp String name;
    AudioFormatDescription format;
    AudioChannelLayout[] channelMasks;
    int[] sampleRates;
    int encapsulationType;
}
