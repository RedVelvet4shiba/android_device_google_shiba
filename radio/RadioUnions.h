#pragma once

#include "../include/Comparable.h"

#include <android/hardware/radio/data/EpsQos.h>
#include <android/hardware/radio/data/NrQos.h>
#include <android/hardware/radio/network/Cdma2000RegistrationInfo.h>
#include <android/hardware/radio/network/CellIdentityCdma.h>
#include <android/hardware/radio/network/CellIdentityGsm.h>
#include <android/hardware/radio/network/CellIdentityLte.h>
#include <android/hardware/radio/network/CellIdentityNr.h>
#include <android/hardware/radio/network/CellIdentityTdscdma.h>
#include <android/hardware/radio/network/CellIdentityWcdma.h>
#include <android/hardware/radio/network/CellInfoCdma.h>
#include <android/hardware/radio/network/CellInfoGsm.h>
#include <android/hardware/radio/network/CellInfoLte.h>
#include <android/hardware/radio/network/CellInfoNr.h>
#include <android/hardware/radio/network/CellInfoTdscdma.h>
#include <android/hardware/radio/network/CellInfoWcdma.h>
#include <android/hardware/radio/network/EutranRegistrationInfo.h>
#include <android/hardware/radio/network/NrVopsInfo.h>
#include <android/hardware/radio/sim/Plmn.h>
#include <binder/Parcel.h>
#include <binder/Parcelable.h>

#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace android::hardware::radio
{
template <typename T>
class IntUnion : public Comparable<T>
{
  public:
    int32_t tag = 0;
    int32_t value = 0;

    auto tie() const { return std::tie(tag, value); }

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
}

namespace android::hardware::radio::data
{
class QosFilterIpsecSpi : public IntUnion<QosFilterIpsecSpi>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        value_,
    };
};

class QosFilterIpv6FlowLabel : public IntUnion<QosFilterIpv6FlowLabel>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        value_,
    };
};

class QosFilterTypeOfService : public IntUnion<QosFilterTypeOfService>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        value_,
    };
};

class Qos : public Comparable<Qos>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        eps,
        nr,
    };

    int32_t tag = noinit;
    bool noinitValue = false;
    EpsQos epsQos;
    NrQos nrQos;

    auto tie() const { return std::tie(tag, noinitValue, epsQos, nrQos); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == eps)
            return parcel->readParcelable(&epsQos);

        if (tag == nr)
            return parcel->readParcelable(&nrQos);

        return parcel->readBool(&noinitValue);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == eps)
            return parcel->writeParcelable(epsQos);

        if (tag == nr)
            return parcel->writeParcelable(nrQos);

        return parcel->writeBool(noinitValue);
    }
};
}

namespace android::hardware::radio::sim
{
class CarrierInfo : public Comparable<CarrierInfo>
{
  public:
    std::string mcc;
    std::string mnc;
    std::unique_ptr<std::string> spn;
    std::unique_ptr<std::string> gid1;
    std::unique_ptr<std::string> gid2;
    std::unique_ptr<std::string> imsiPrefix;
    std::unique_ptr<std::vector<std::unique_ptr<Plmn>>> ehplmn;
    std::unique_ptr<std::string> iccid;
    std::unique_ptr<std::string> impi;

    CarrierInfo() = default;
    CarrierInfo(const CarrierInfo& other) : mcc(other.mcc), mnc(other.mnc) {}
    CarrierInfo& operator=(const CarrierInfo& other)
    {
        mcc = other.mcc;
        mnc = other.mnc;

        return *this;
    }

    auto tie() const { return std::tie(mcc, mnc); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        size_t start = parcel->dataPosition();
        int32_t size;

        if (status_t status = parcel->readInt32(&size); status != OK)
            return status;

        if (size < 4)
            return BAD_VALUE;

        status_t status = parcel->readUtf8FromUtf16(&mcc);
        if (status == OK)
            status = parcel->readUtf8FromUtf16(&mnc);

        if (status == OK)
            status = parcel->readUtf8FromUtf16(&spn);

        if (status == OK)
            status = parcel->readUtf8FromUtf16(&gid1);

        if (status == OK)
            status = parcel->readUtf8FromUtf16(&gid2);

        if (status == OK)
            status = parcel->readUtf8FromUtf16(&imsiPrefix);

        if (status == OK)
            status = parcel->readParcelableVector(&ehplmn);

        if (status == OK)
            status = parcel->readUtf8FromUtf16(&iccid);

        if (status == OK)
            status = parcel->readUtf8FromUtf16(&impi);

        parcel->setDataPosition(start + size);

        return status;
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        size_t start = parcel->dataPosition();
        parcel->writeInt32(0);
        parcel->writeUtf8AsUtf16(mcc);
        parcel->writeUtf8AsUtf16(mnc);

        for (int i = 0; i < 4; i++)
            parcel->writeInt32(-1);

        parcel->writeInt32(-1);
        parcel->writeInt32(-1);
        parcel->writeInt32(-1);

        size_t end = parcel->dataPosition();
        parcel->setDataPosition(start);
        parcel->writeInt32(end - start);
        parcel->setDataPosition(end);

        return OK;
    }
};
}

namespace android::hardware::radio::network
{
class AccessTechnologySpecificInfo : public Comparable<AccessTechnologySpecificInfo>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        cdmaInfo,
        eutranInfo,
        ngranNrVopsInfo,
        geranDtmSupported,
    };

    int32_t tag = noinit;
    bool boolValue = false;
    Cdma2000RegistrationInfo cdma;
    EutranRegistrationInfo eutran;
    NrVopsInfo nrVops;

    auto tie() const { return std::tie(tag, boolValue, cdma, eutran, nrVops); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag == cdmaInfo)
            return parcel->readParcelable(&cdma);

        if (tag == eutranInfo)
            return parcel->readParcelable(&eutran);

        if (tag == ngranNrVopsInfo)
            return parcel->readParcelable(&nrVops);

        return parcel->readBool(&boolValue);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag == cdmaInfo)
            return parcel->writeParcelable(cdma);

        if (tag == eutranInfo)
            return parcel->writeParcelable(eutran);

        if (tag == ngranNrVopsInfo)
            return parcel->writeParcelable(nrVops);

        return parcel->writeBool(boolValue);
    }
};

class CellIdentity : public Comparable<CellIdentity>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        gsm,
        wcdma,
        tdscdma,
        cdma,
        lte,
        nr,
    };

    int32_t tag = noinit;
    bool noinitValue = false;
    CellIdentityGsm gsmId;
    CellIdentityWcdma wcdmaId;
    CellIdentityTdscdma tdscdmaId;
    CellIdentityCdma cdmaId;
    CellIdentityLte lteId;
    CellIdentityNr nrId;

    auto tie() const { return std::tie(tag, noinitValue, gsmId, wcdmaId, tdscdmaId, cdmaId, lteId, nrId); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        switch (tag)
        {
            case gsm: return parcel->readParcelable(&gsmId);
            case wcdma: return parcel->readParcelable(&wcdmaId);
            case tdscdma: return parcel->readParcelable(&tdscdmaId);
            case cdma: return parcel->readParcelable(&cdmaId);
            case lte: return parcel->readParcelable(&lteId);
            case nr: return parcel->readParcelable(&nrId);
        }

        return parcel->readBool(&noinitValue);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        switch (tag)
        {
            case gsm: return parcel->writeParcelable(gsmId);
            case wcdma: return parcel->writeParcelable(wcdmaId);
            case tdscdma: return parcel->writeParcelable(tdscdmaId);
            case cdma: return parcel->writeParcelable(cdmaId);
            case lte: return parcel->writeParcelable(lteId);
            case nr: return parcel->writeParcelable(nrId);
        }

        return parcel->writeBool(noinitValue);
    }
};

class CellInfoRatSpecificInfo : public Comparable<CellInfoRatSpecificInfo>
{
  public:
    enum Tag : int32_t
    {
        gsm,
        wcdma,
        tdscdma,
        lte,
        nr,
        cdma,
    };

    int32_t tag = gsm;
    CellInfoGsm gsmInfo;
    CellInfoWcdma wcdmaInfo;
    CellInfoTdscdma tdscdmaInfo;
    CellInfoLte lteInfo;
    CellInfoNr nrInfo;
    CellInfoCdma cdmaInfo;

    auto tie() const { return std::tie(tag, gsmInfo, wcdmaInfo, tdscdmaInfo, lteInfo, nrInfo, cdmaInfo); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        switch (tag)
        {
            case gsm: return parcel->readParcelable(&gsmInfo);
            case wcdma: return parcel->readParcelable(&wcdmaInfo);
            case tdscdma: return parcel->readParcelable(&tdscdmaInfo);
            case lte: return parcel->readParcelable(&lteInfo);
            case nr: return parcel->readParcelable(&nrInfo);
            case cdma: return parcel->readParcelable(&cdmaInfo);
        }

        return BAD_VALUE;
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        switch (tag)
        {
            case gsm: return parcel->writeParcelable(gsmInfo);
            case wcdma: return parcel->writeParcelable(wcdmaInfo);
            case tdscdma: return parcel->writeParcelable(tdscdmaInfo);
            case lte: return parcel->writeParcelable(lteInfo);
            case nr: return parcel->writeParcelable(nrInfo);
            case cdma: return parcel->writeParcelable(cdmaInfo);
        }

        return BAD_VALUE;
    }
};

class PhysicalChannelConfigBand : public Comparable<PhysicalChannelConfigBand>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        geranBand,
        utranBand,
        eutranBand,
        ngranBand,
    };

    int32_t tag = noinit;
    int32_t value = 0;

    auto tie() const { return std::tie(tag, value); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag != noinit)
            return parcel->readInt32(&value);

        bool unused;

        return parcel->readBool(&unused);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag != noinit)
            return parcel->writeInt32(value);

        return parcel->writeBool(false);
    }
};

class RadioAccessSpecifierBands : public Comparable<RadioAccessSpecifierBands>
{
  public:
    enum Tag : int32_t
    {
        noinit,
        geranBands,
        utranBands,
        eutranBands,
        ngranBands,
    };

    int32_t tag = noinit;
    std::vector<int32_t> bands;

    auto tie() const { return std::tie(tag, bands); }

    status_t readFromParcel(const Parcel* parcel) override
    {
        if (status_t status = parcel->readInt32(&tag); status != OK)
            return status;

        if (tag != noinit)
            return parcel->readInt32Vector(&bands);

        bool unused;

        return parcel->readBool(&unused);
    }

    status_t writeToParcel(Parcel* parcel) const override
    {
        if (status_t status = parcel->writeInt32(tag); status != OK)
            return status;

        if (tag != noinit)
            return parcel->writeInt32Vector(bands);

        return parcel->writeBool(false);
    }
};
}
