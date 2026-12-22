package android.hardware.audio.core;

import android.hardware.audio.core.IStreamOut;
import android.hardware.audio.core.StreamDescriptor;

parcelable OpenOutputStreamReturn {
    IStreamOut stream;
    StreamDescriptor desc;
}
