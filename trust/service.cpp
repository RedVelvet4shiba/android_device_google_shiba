#include "../include/DeathHandler.h"

#include <android/hardware/usb/IUsb.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>
#include <vendor/lineage/trust/1.0/IUsbRestrict.h>

#include <atomic>

namespace
{
using android::sp;
using android::hardware::Return;
using android::hardware::Void;
using android::hardware::usb::IUsb;

class UsbRestrict : public vendor::lineage::trust::V1_0::IUsbRestrict
{
    sp<IUsb> _usb;
    std::atomic<bool> _enabled = false;
    std::atomic<int64_t> _transaction = 0;

  public:
    explicit UsbRestrict(const sp<IUsb>& usb) : _usb(usb) {}

    Return<bool> isEnabled() override { return _enabled.load(); }

    Return<void> setEnabled(bool enabled) override
    {
        if (_usb->enableUsbData(android::String16("port0"), !enabled, ++_transaction).isOk())
            _enabled = enabled;

        return Void();
    }
};
}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    auto usb = android::waitForVintfService<IUsb>();
    if (!usb)
        return 1;

    sp<shiba::DeathHandler> death = new shiba::DeathHandler();

    if (android::IInterface::asBinder(usb)->linkToDeath(death) != android::OK)
        return 1;

    sp<UsbRestrict> restrict = new UsbRestrict(usb);

    if (restrict->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
