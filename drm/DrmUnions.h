#pragma once

#include "../include/Comparable.h"

#include <android/hardware/common/NativeHandle.h>
#include <android/hardware/drm/SharedBuffer.h>
#include <binder/Parcel.h>
#include <binder/Parcelable.h>

#include <string>
#include <tuple>

namespace android::hardware::drm
{
class DestinationBuffer : public Comparable<DestinationBuffer>
{
  public:
    enum Tag : int32_t
    {
        nonsecureMemory,
        secureMemory,
    };

    int32_t tag = nonsecureMemory;
    SharedBuffer nonsecure;
    common::NativeHandle secure;

    auto tie() const { return std::tie(tag, nonsecure, secure); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == secureMemory)
            return parcel->readParcelable(&secure);

        return parcel->readParcelable(&nonsecure);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == secureMemory)
            return parcel->writeParcelable(secure);

        return parcel->writeParcelable(nonsecure);
    }
};

class DrmMetricValue : public Comparable<DrmMetricValue>
{
  public:
    enum Tag : int32_t
    {
        int64Value,
        doubleValue,
        stringValue,
    };

    int32_t tag = int64Value;
    int64_t int64 = 0;
    double real = 0;
    std::string string;

    auto tie() const { return std::tie(tag, int64, real, string); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == doubleValue)
            return parcel->readDouble(&real);

        if (tag == stringValue)
            return parcel->readUtf8FromUtf16(&string);

        return parcel->readInt64(&int64);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == doubleValue)
            return parcel->writeDouble(real);

        if (tag == stringValue)
            return parcel->writeUtf8AsUtf16(string);

        return parcel->writeInt64(int64);
    }
};
}
