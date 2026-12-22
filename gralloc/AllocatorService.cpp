#include <android/hardware/graphics/allocator/4.0/IAllocator.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>

using android::hardware::graphics::allocator::V4_0::IAllocator;

extern "C" IAllocator* createShibaAllocator();

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(4, true);

    android::sp<IAllocator> allocator = createShibaAllocator();
    if (allocator->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
