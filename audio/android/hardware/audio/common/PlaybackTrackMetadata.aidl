package android.hardware.audio.common;

import android.media.audio.common.AudioChannelLayout;

parcelable PlaybackTrackMetadata {
    int usage;
    int contentType;
    float gain;
    AudioChannelLayout channelMask;
}
