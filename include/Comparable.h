#pragma once

#include <binder/Parcelable.h>

namespace android::hardware
{
template <typename T>
class Comparable : public Parcelable
{
  public:
    bool operator==(const T& other) const { return static_cast<const T*>(this)->tie() == other.tie(); }
    bool operator!=(const T& other) const { return !(*this == other); }
    bool operator<(const T& other) const { return static_cast<const T*>(this)->tie() < other.tie(); }
    bool operator>(const T& other) const { return other < *static_cast<const T*>(this); }
    bool operator<=(const T& other) const { return !(other < *static_cast<const T*>(this)); }
    bool operator>=(const T& other) const { return !(*static_cast<const T*>(this) < other); }
};
}
