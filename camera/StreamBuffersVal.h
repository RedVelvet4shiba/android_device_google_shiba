#pragma once

#include <android/hardware/camera/device/StreamBuffer.h>
#include <binder/Parcel.h>

namespace android::hardware::camera::device
{
class StreamBuffersVal : public Parcelable
{
  public:
    int32_t tag = 0;
    int32_t error = 4;
    std::vector<StreamBuffer> buffers;

    auto tie() const { return std::tie(tag, error, buffers); }
    bool operator==(const StreamBuffersVal& other) const { return tie() == other.tie(); }
    bool operator!=(const StreamBuffersVal& other) const { return tie() != other.tie(); }
    bool operator<(const StreamBuffersVal& other) const { return tie() < other.tie(); }
    bool operator>(const StreamBuffersVal& other) const { return tie() > other.tie(); }
    bool operator<=(const StreamBuffersVal& other) const { return tie() <= other.tie(); }
    bool operator>=(const StreamBuffersVal& other) const { return tie() >= other.tie(); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (auto status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == 0)
            return parcel->readInt32(&error);

        if (tag == 1)
            return parcel->readParcelableVector(&buffers);

        return BAD_VALUE;
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (auto status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == 0)
            return parcel->writeInt32(error);

        if (tag == 1)
            return parcel->writeParcelableVector(buffers);

        return BAD_VALUE;
    }
};
}
