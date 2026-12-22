#pragma once

#include <android/hardware/camera/device/ErrorMsg.h>
#include <android/hardware/camera/device/ShutterMsg.h>
#include <binder/Parcel.h>

namespace android::hardware::camera::device
{
class NotifyMsg : public Parcelable
{
  public:
    int32_t tag = 0;
    ErrorMsg error;
    ShutterMsg shutter;

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (auto status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == 0)
            return parcel->readParcelable(&error);

        if (tag == 1)
            return parcel->readParcelable(&shutter);

        return BAD_VALUE;
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (auto status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == 0)
            return parcel->writeParcelable(error);

        if (tag == 1)
            return parcel->writeParcelable(shutter);

        return BAD_VALUE;
    }
};
}
