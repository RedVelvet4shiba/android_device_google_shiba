package android.media.audio.common;

import android.media.audio.common.AudioDeviceAddress;
import android.media.audio.common.AudioDeviceDescription;

parcelable AudioDevice {
    AudioDeviceDescription type;
    AudioDeviceAddress address;
}
