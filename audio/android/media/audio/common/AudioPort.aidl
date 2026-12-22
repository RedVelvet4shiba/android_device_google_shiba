package android.media.audio.common;

import android.media.audio.common.AudioGain;
import android.media.audio.common.AudioIoFlags;
import android.media.audio.common.AudioPortExt;
import android.media.audio.common.AudioProfile;
import android.media.audio.common.ExtraAudioDescriptor;

parcelable AudioPort {
    int id;
    @utf8InCpp String name;
    AudioProfile[] profiles;
    AudioIoFlags flags;
    ExtraAudioDescriptor[] extraAudioDescriptors;
    AudioGain[] gains;
    AudioPortExt ext;
}
