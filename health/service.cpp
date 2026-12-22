#include <health/utils.h>
#include <health2impl/BinderHealth.h>
#include <health2impl/Health.h>

using ::android::sp;
using ::android::hardware::health::InitHealthdConfig;
using ::android::hardware::health::V2_1::implementation::BinderHealth;
using ::android::hardware::health::V2_1::implementation::Health;

int main()
{
    auto config = std::make_unique<healthd_config>();
    InitHealthdConfig(config.get());

    sp<Health> health = new Health(std::move(config));
    sp<BinderHealth> binder = new BinderHealth("default", health);

    return binder->StartLoop();
}
