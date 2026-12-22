#include "BootControl.h"

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <hidl/HidlTransportSupport.h>

using android::hardware::boot::V1_1::IBootControl;
using android::hardware::boot::V1_1::implementation::HIDL_FETCH_IBootControl;

int main() {
    android::hardware::configureRpcThreadpool(1, true);
    auto suffix = android::base::GetProperty("ro.boot.slot_suffix", "");
    if (suffix != "_a" && suffix != "_b") {
        LOG(ERROR) << "Invalid boot slot suffix";
        return 1;
    }

    android::sp<IBootControl> boot = HIDL_FETCH_IBootControl("default");
    if (!boot || boot->getNumberSlots() != 2) {
        LOG(ERROR) << "Failed to initialize shiba boot slots";
        return 1;
    }
    if (boot->registerAsService() != android::OK) {
        LOG(ERROR) << "Failed to register shiba boot control";
        return 1;
    }
    android::hardware::joinRpcThreadpool();
    return 1;
}
