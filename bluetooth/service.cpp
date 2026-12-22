#include <android/hardware/bluetooth/1.1/IBluetoothHci.h>
#include <android/hardware/bluetooth/BnBluetoothHciCallbacks.h>
#include <android/hardware/bluetooth/IBluetoothHci.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>
#include <unistd.h>

namespace
{
using android::sp;
using android::binder::Status;
using android::hardware::Return;
using android::hardware::Void;

namespace aidl = android::hardware::bluetooth;
namespace V1_0 = android::hardware::bluetooth::V1_0;
namespace V1_1 = android::hardware::bluetooth::V1_1;
using V1_0::HciPacket;

class Callbacks : public aidl::BnBluetoothHciCallbacks
{
  public:
    Callbacks(const sp<V1_0::IBluetoothHciCallbacks>& callback, const sp<V1_1::IBluetoothHciCallbacks>& iso)
        : _callback(callback), _iso(iso)
    {}

    Status initializationComplete(aidl::Status status) override
    {
        V1_0::Status result = V1_0::Status::UNKNOWN;

        switch (status)
        {
            case aidl::Status::SUCCESS: result = V1_0::Status::SUCCESS; break;
            case aidl::Status::UNABLE_TO_OPEN_INTERFACE: result = V1_0::Status::TRANSPORT_ERROR; break;
            case aidl::Status::HARDWARE_INITIALIZATION_ERROR:
            case aidl::Status::ALREADY_INITIALIZED: result = V1_0::Status::INITIALIZATION_ERROR; break;
            default: break;
        }

        ALOGI("Bluetooth HCI initialization status %d", static_cast<int>(status));

        return forward(_callback->initializationComplete(result));
    }

    Status aclDataReceived(const std::vector<uint8_t>& data) override
    {
        return forward(_callback->aclDataReceived(data));
    }

    Status hciEventReceived(const std::vector<uint8_t>& data) override
    {
        return forward(_callback->hciEventReceived(data));
    }

    Status isoDataReceived(const std::vector<uint8_t>& data) override
    {
        if (!_iso)
            return Status::ok();

        return forward(_iso->isoDataReceived(data));
    }

    Status scoDataReceived(const std::vector<uint8_t>& data) override
    {
        return forward(_callback->scoDataReceived(data));
    }

  private:
    static Status forward(const Return<void>& result)
    {
        if (result.isOk())
            return Status::ok();

        return Status::fromStatusT(android::DEAD_OBJECT);
    }

    sp<V1_0::IBluetoothHciCallbacks> _callback;
    sp<V1_1::IBluetoothHciCallbacks> _iso;
};

class VendorDeath : public android::IBinder::DeathRecipient
{
    void binderDied(const android::wp<android::IBinder>&) override
    {
        ALOGE("Bluetooth vendor HCI service died");
        _exit(1);
    }
};

class ClientDeath : public android::hardware::hidl_death_recipient
{
  public:
    explicit ClientDeath(const sp<aidl::IBluetoothHci>& hci) : _hci(hci) {}

    void serviceDied(uint64_t, const android::wp<android::hidl::base::V1_0::IBase>&) override { _hci->close(); }

  private:
    sp<aidl::IBluetoothHci> _hci;
};

class Bluetooth : public V1_1::IBluetoothHci
{
  public:
    explicit Bluetooth(const sp<aidl::IBluetoothHci>& hci) : _hci(hci), _death(new ClientDeath(hci)) {}

    Return<void> initialize(const sp<V1_0::IBluetoothHciCallbacks>& callback) override
    {
        return start(callback, nullptr);
    }

    Return<void> initialize_1_1(const sp<V1_1::IBluetoothHciCallbacks>& callback) override
    {
        return start(callback, callback);
    }

    Return<void> sendAclData(const HciPacket& data) override
    {
        return finish(_hci->sendAclData(std::vector<uint8_t>(data.begin(), data.end())));
    }

    Return<void> sendHciCommand(const HciPacket& data) override
    {
        return finish(_hci->sendHciCommand(std::vector<uint8_t>(data.begin(), data.end())));
    }

    Return<void> sendIsoData(const HciPacket& data) override
    {
        return finish(_hci->sendIsoData(std::vector<uint8_t>(data.begin(), data.end())));
    }

    Return<void> sendScoData(const HciPacket& data) override
    {
        return finish(_hci->sendScoData(std::vector<uint8_t>(data.begin(), data.end())));
    }

    Return<void> close() override
    {
        if (_client)
            _client->unlinkToDeath(_death).isOk();

        _client.clear();

        return finish(_hci->close());
    }

  private:
    Return<void> start(const sp<V1_0::IBluetoothHciCallbacks>& callback, const sp<V1_1::IBluetoothHciCallbacks>& iso)
    {
        if (!callback)
            return Void();

        if (!callback->linkToDeath(_death, 0).withDefault(false))
            return Void();

        _client = callback;

        return finish(_hci->initialize(new Callbacks(callback, iso)));
    }

    static Return<void> finish(const Status& status)
    {
        if (status.isOk())
            return Void();

        ALOGE("Bluetooth HCI transaction failed: %s", status.toString8().c_str());

        return android::hardware::Status::fromStatusT(android::DEAD_OBJECT);
    }

    sp<aidl::IBluetoothHci> _hci;
    sp<ClientDeath> _death;
    sp<V1_0::IBluetoothHciCallbacks> _client;
};
}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    sp<aidl::IBluetoothHci> hci = android::waitForVintfService<aidl::IBluetoothHci>();
    if (!hci)
        return 1;

    sp<VendorDeath> death = new VendorDeath();

    if (android::IInterface::asBinder(hci)->linkToDeath(death) != android::OK)
        return 1;

    sp<Bluetooth> service = new Bluetooth(hci);
    if (service->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
