package android.media.audio.common;

import android.media.audio.common.AudioDevice;
import android.media.audio.common.AudioFormatDescription;

parcelable AudioPortDeviceExt {
    AudioDevice device;
    int flags;
    AudioFormatDescription[] encodedFormats;
    int encapsulationModes;
    int encapsulationMetadataTypes;
}
