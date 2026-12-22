#include "Radio.h"

#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>

int main()
{
    android::ProcessState::self()->setThreadPoolMaxThreadCount(4);
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(4, true);

    for (const char* slot : {"slot1", "slot2"})
    {
        android::sp<shiba::Radio> radio = new shiba::Radio(slot);

        if (radio->registerAsService(slot) != android::OK)
            return 1;
    }

    shiba::makeConfig()->registerAsService();

    android::hardware::joinRpcThreadpool();

    return 0;
}
