#pragma once

#include <android/media/audio/common/AudioPortDeviceExt.h>
#include <android/media/audio/common/AudioPortMixExt.h>

namespace android::media::audio::common
{
class AudioPortExt : public Parcelable
{
  public:
    enum Tag : int32_t
    {
        unspecified,
        device,
        mix,
        session,
    };

    int32_t tag = unspecified;
    int32_t value = 0;
    AudioPortDeviceExt deviceExt;
    AudioPortMixExt mixExt;

    auto tie() const { return std::tie(tag, value, deviceExt, mixExt); }
    bool operator==(const AudioPortExt& other) const { return tie() == other.tie(); }
    bool operator!=(const AudioPortExt& other) const { return tie() != other.tie(); }
    bool operator<(const AudioPortExt& other) const { return tie() < other.tie(); }
    bool operator>(const AudioPortExt& other) const { return tie() > other.tie(); }
    bool operator<=(const AudioPortExt& other) const { return tie() <= other.tie(); }
    bool operator>=(const AudioPortExt& other) const { return tie() >= other.tie(); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == device)
            return parcel->readParcelable(&deviceExt);

        if (tag == mix)
            return parcel->readParcelable(&mixExt);

        return parcel->readInt32(&value);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == device)
            return parcel->writeParcelable(deviceExt);

        if (tag == mix)
            return parcel->writeParcelable(mixExt);

        return parcel->writeInt32(value);
    }
};
}
