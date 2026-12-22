package android.hardware.audio.core;

import android.hardware.audio.core.IStreamIn;
import android.hardware.audio.core.StreamDescriptor;

parcelable OpenInputStreamReturn {
    IStreamIn stream;
    StreamDescriptor desc;
}
