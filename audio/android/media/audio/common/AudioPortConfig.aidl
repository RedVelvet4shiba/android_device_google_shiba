package android.media.audio.common;

import android.media.audio.common.AudioChannelLayout;
import android.media.audio.common.AudioFormatDescription;
import android.media.audio.common.AudioGainConfig;
import android.media.audio.common.AudioIoFlags;
import android.media.audio.common.AudioPortExt;
import android.media.audio.common.Int;

parcelable AudioPortConfig {
    int id;
    int portId;
    @nullable Int sampleRate;
    @nullable AudioChannelLayout channelMask;
    @nullable AudioFormatDescription format;
    @nullable AudioGainConfig gain;
    @nullable AudioIoFlags flags;
    AudioPortExt ext;
}
