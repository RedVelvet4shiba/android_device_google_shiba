#pragma once

#include <binder/IBinder.h>
#include <unistd.h>

namespace shiba
{
class DeathHandler : public android::IBinder::DeathRecipient
{
  public:
    void binderDied(const android::wp<android::IBinder>&) override { _exit(1); }
};
}
