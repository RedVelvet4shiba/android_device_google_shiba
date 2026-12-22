#pragma once

#include "../include/Comparable.h"

#include <android/hardware/common/NativeHandle.h>
#include <android/hardware/media/bufferpool2/BufferStatusMessage.h>
#include <android/hardware/media/c2/ValueRange.h>
#include <binder/Parcel.h>
#include <binder/Parcelable.h>
#include <ui/GraphicBuffer.h>

#include <tuple>
#include <vector>

namespace android::hardware
{
class HardwareBuffer : public Comparable<HardwareBuffer>
{
  public:
    sp<GraphicBuffer> buffer;

    auto tie() const { return std::tie(buffer); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        buffer = new GraphicBuffer();

        return parcel->read(*buffer);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (!buffer)
            return BAD_VALUE;

        return parcel->write(*buffer);
    }
};
}

namespace android::hardware::media::c2
{
class BaseBlock : public Comparable<BaseBlock>
{
  public:
    enum Tag : int32_t
    {
        nativeBlock,
        hwbBlock,
        pooledBlock,
    };

    int32_t tag = nativeBlock;
    common::NativeHandle native;
    HardwareBuffer hardware;
    bufferpool2::BufferStatusMessage pooled;

    auto tie() const { return std::tie(tag, native, hardware, pooled); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == hwbBlock)
            return parcel->readParcelable(&hardware);

        if (tag == pooledBlock)
            return parcel->readParcelable(&pooled);

        return parcel->readParcelable(&native);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == hwbBlock)
            return parcel->writeParcelable(hardware);

        if (tag == pooledBlock)
            return parcel->writeParcelable(pooled);

        return parcel->writeParcelable(native);
    }
};

class FieldSupportedValues : public Comparable<FieldSupportedValues>
{
  public:
    enum Tag : int32_t
    {
        empty,
        range,
        values,
        flags,
    };

    int32_t tag = empty;
    bool emptyValue = false;
    ValueRange rangeValue;
    std::vector<int64_t> list;

    auto tie() const { return std::tie(tag, emptyValue, rangeValue, list); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == range)
            return parcel->readParcelable(&rangeValue);

        if (tag == values || tag == flags)
            return parcel->readInt64Vector(&list);

        return parcel->readBool(&emptyValue);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == range)
            return parcel->writeParcelable(rangeValue);

        if (tag == values || tag == flags)
            return parcel->writeInt64Vector(list);

        return parcel->writeBool(emptyValue);
    }
};
}
