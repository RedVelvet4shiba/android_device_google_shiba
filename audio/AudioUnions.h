#pragma once

#include <binder/Parcel.h>
#include <binder/Parcelable.h>

#include <string>
#include <tuple>
#include <vector>

namespace android::media::audio::common
{
class IntUnion : public Parcelable
{
  public:
    int32_t tag = 0;
    int32_t value = 0;

    auto tie() const { return std::tie(tag, value); }
    bool operator==(const IntUnion& other) const { return tie() == other.tie(); }
    bool operator!=(const IntUnion& other) const { return tie() != other.tie(); }
    bool operator<(const IntUnion& other) const { return tie() < other.tie(); }
    bool operator>(const IntUnion& other) const { return tie() > other.tie(); }
    bool operator<=(const IntUnion& other) const { return tie() <= other.tie(); }
    bool operator>=(const IntUnion& other) const { return tie() >= other.tie(); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        return parcel->readInt32(&value);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        return parcel->writeInt32(value);
    }
};

class AudioChannelLayout : public IntUnion
{
  public:
    enum Tag : int32_t
    {
        none,
        invalid,
        indexMask,
        layoutMask,
        voiceMask,
    };
};

class AudioIoFlags : public IntUnion
{
  public:
    enum Tag : int32_t
    {
        input,
        output,
    };
};

class AudioPortMixExtUseCase : public IntUnion
{
  public:
    enum Tag : int32_t
    {
        unspecified,
        stream,
        source,
    };
};

class AudioDeviceAddress : public Parcelable
{
  public:
    enum Tag : int32_t
    {
        id,
        mac,
        ipv4,
        ipv6,
        alsa,
    };

    int32_t tag = id;
    std::string text;
    std::vector<uint8_t> bytes;
    std::vector<int32_t> ints;

    auto tie() const { return std::tie(tag, text, bytes, ints); }
    bool operator==(const AudioDeviceAddress& other) const { return tie() == other.tie(); }
    bool operator!=(const AudioDeviceAddress& other) const { return tie() != other.tie(); }
    bool operator<(const AudioDeviceAddress& other) const { return tie() < other.tie(); }
    bool operator>(const AudioDeviceAddress& other) const { return tie() > other.tie(); }
    bool operator<=(const AudioDeviceAddress& other) const { return tie() <= other.tie(); }
    bool operator>=(const AudioDeviceAddress& other) const { return tie() >= other.tie(); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == id)
            return parcel->readUtf8FromUtf16(&text);

        if (tag == mac || tag == ipv4)
            return parcel->readByteVector(&bytes);

        return parcel->readInt32Vector(&ints);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == id)
            return parcel->writeUtf8AsUtf16(text);

        if (tag == mac || tag == ipv4)
            return parcel->writeByteVector(bytes);

        return parcel->writeInt32Vector(ints);
    }
};
}
