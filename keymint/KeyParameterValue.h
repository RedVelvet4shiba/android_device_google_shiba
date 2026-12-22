#pragma once

#include <android/hardware/security/keymint/Algorithm.h>
#include <android/hardware/security/keymint/BlockMode.h>
#include <android/hardware/security/keymint/Digest.h>
#include <android/hardware/security/keymint/EcCurve.h>
#include <android/hardware/security/keymint/HardwareAuthenticatorType.h>
#include <android/hardware/security/keymint/KeyOrigin.h>
#include <android/hardware/security/keymint/KeyPurpose.h>
#include <android/hardware/security/keymint/PaddingMode.h>
#include <android/hardware/security/keymint/SecurityLevel.h>
#include <array>
#include <binder/Parcel.h>
#include <binder/Status.h>
#include <cassert>
#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>
#include <utils/String16.h>
#include <variant>
#include <vector>

#ifndef __BIONIC__
#define __assert2(a, b, c, d) ((void)0)
#endif

namespace android
{
namespace hardware
{
namespace security
{
namespace keymint
{
class KeyParameterValue : public ::android::Parcelable
{
  public:
    enum class Tag : int32_t
    {
        invalid = 0,
        algorithm = 1,
        blockMode = 2,
        paddingMode = 3,
        digest = 4,
        ecCurve = 5,
        origin = 6,
        keyPurpose = 7,
        hardwareAuthenticatorType = 8,
        securityLevel = 9,
        boolValue = 10,
        integer = 11,
        longInteger = 12,
        dateTime = 13,
        blob = 14,
    };

    static const inline Tag invalid = Tag::invalid;
    static const inline Tag algorithm = Tag::algorithm;
    static const inline Tag blockMode = Tag::blockMode;
    static const inline Tag paddingMode = Tag::paddingMode;
    static const inline Tag digest = Tag::digest;
    static const inline Tag ecCurve = Tag::ecCurve;
    static const inline Tag origin = Tag::origin;
    static const inline Tag keyPurpose = Tag::keyPurpose;
    static const inline Tag hardwareAuthenticatorType = Tag::hardwareAuthenticatorType;
    static const inline Tag securityLevel = Tag::securityLevel;
    static const inline Tag boolValue = Tag::boolValue;
    static const inline Tag integer = Tag::integer;
    static const inline Tag longInteger = Tag::longInteger;
    static const inline Tag dateTime = Tag::dateTime;
    static const inline Tag blob = Tag::blob;

    template <typename _Tp>
    static constexpr bool _not_self =
        !std::is_same_v<std::remove_cv_t<std::remove_reference_t<_Tp>>, KeyParameterValue>;

    KeyParameterValue() : _value(std::in_place_index<static_cast<size_t>(invalid)>, int32_t(0)) {}

    template <typename _Tp, typename = std::enable_if_t<_not_self<_Tp>>>
    constexpr KeyParameterValue(_Tp&& _arg) : _value(std::forward<_Tp>(_arg))
    {}

    template <size_t _Np, typename... _Tp>
    constexpr explicit KeyParameterValue(std::in_place_index_t<_Np>, _Tp&&... _args)
        : _value(std::in_place_index<_Np>, std::forward<_Tp>(_args)...)
    {}

    template <Tag _tag, typename... _Tp>
    static KeyParameterValue make(_Tp&&... _args)
    {
        return KeyParameterValue(std::in_place_index<static_cast<size_t>(_tag)>, std::forward<_Tp>(_args)...);
    }

    template <Tag _tag, typename _Tp, typename... _Up>
    static KeyParameterValue make(std::initializer_list<_Tp> _il, _Up&&... _args)
    {
        return KeyParameterValue(std::in_place_index<static_cast<size_t>(_tag)>, std::move(_il),
                                 std::forward<_Up>(_args)...);
    }

    Tag getTag() const { return static_cast<Tag>(_value.index()); }

    template <Tag _tag>
    const auto& get() const
    {
        if (getTag() != _tag)
            __assert2(__FILE__, __LINE__, __PRETTY_FUNCTION__, "bad access: a wrong tag");

        return std::get<static_cast<size_t>(_tag)>(_value);
    }

    template <Tag _tag>
    auto& get()
    {
        if (getTag() != _tag)
            __assert2(__FILE__, __LINE__, __PRETTY_FUNCTION__, "bad access: a wrong tag");

        return std::get<static_cast<size_t>(_tag)>(_value);
    }

    template <Tag _tag, typename... _Tp>
    void set(_Tp&&... _args)
    {
        _value.emplace<static_cast<size_t>(_tag)>(std::forward<_Tp>(_args)...);
    }

    inline bool operator!=(const KeyParameterValue& rhs) const { return _value != rhs._value; }
    inline bool operator<(const KeyParameterValue& rhs) const { return _value < rhs._value; }
    inline bool operator<=(const KeyParameterValue& rhs) const { return _value <= rhs._value; }
    inline bool operator==(const KeyParameterValue& rhs) const { return _value == rhs._value; }
    inline bool operator>(const KeyParameterValue& rhs) const { return _value > rhs._value; }
    inline bool operator>=(const KeyParameterValue& rhs) const { return _value >= rhs._value; }

    ::android::status_t readFromParcel(const ::android::Parcel* _aidl_parcel) final;
    ::android::status_t writeToParcel(::android::Parcel* _aidl_parcel) const final;
    static const ::android::String16& getParcelableDescriptor()
    {
        static const ::android::StaticString16 DESCRIPTOR(u"android.hardware.security.keymint.KeyParameterValue");

        return DESCRIPTOR;
    }

  private:
    std::variant<int32_t, ::android::hardware::security::keymint::Algorithm,
                 ::android::hardware::security::keymint::BlockMode, ::android::hardware::security::keymint::PaddingMode,
                 ::android::hardware::security::keymint::Digest, ::android::hardware::security::keymint::EcCurve,
                 ::android::hardware::security::keymint::KeyOrigin, ::android::hardware::security::keymint::KeyPurpose,
                 ::android::hardware::security::keymint::HardwareAuthenticatorType,
                 ::android::hardware::security::keymint::SecurityLevel, bool, int32_t, int64_t, int64_t,
                 ::std::vector<uint8_t>>
        _value;
};
}
}
}
}
