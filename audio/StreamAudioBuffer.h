#pragma once

#include <android/hardware/common/fmq/MQDescriptor.h>

namespace android::hardware::audio::core
{
class StreamAudioBuffer : public Parcelable
{
  public:
    enum Tag : int32_t
    {
        fmq,
        mmap,
    };

    int32_t tag = fmq;
    ::android::hardware::common::fmq::MQDescriptor queue;

    auto tie() const { return std::tie(tag, queue); }
    bool operator==(const StreamAudioBuffer& other) const { return tie() == other.tie(); }
    bool operator!=(const StreamAudioBuffer& other) const { return tie() != other.tie(); }
    bool operator<(const StreamAudioBuffer& other) const { return tie() < other.tie(); }
    bool operator>(const StreamAudioBuffer& other) const { return tie() > other.tie(); }
    bool operator<=(const StreamAudioBuffer& other) const { return tie() <= other.tie(); }
    bool operator>=(const StreamAudioBuffer& other) const { return tie() >= other.tie(); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag != fmq)
            return BAD_VALUE;

        return parcel->readParcelable(&queue);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        return parcel->writeParcelable(queue);
    }
};
}
