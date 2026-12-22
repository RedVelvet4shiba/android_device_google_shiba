package android.media.audio.common;

import android.media.audio.common.AudioPortMixExtUseCase;

parcelable AudioPortMixExt {
    int handle;
    AudioPortMixExtUseCase usecase;
    int maxOpenStreamCount;
    int maxActiveStreamCount;
    int recommendedMuteDurationMs;
}
