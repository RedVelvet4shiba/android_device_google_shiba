#include "../include/DeathHandler.h"

#include <android/hardware/nfc/1.2/INfc.h>
#include <android/hardware/nfc/BnNfcClientCallback.h>
#include <android/hardware/nfc/INfc.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>

#include <condition_variable>
#include <mutex>

namespace
{
using android::sp;
using android::binder::Status;
using android::hardware::hidl_vec;
using android::hardware::Return;
using android::hardware::Void;

namespace aidl = android::hardware::nfc;
namespace V1_0 = android::hardware::nfc::V1_0;
namespace V1_1 = android::hardware::nfc::V1_1;
namespace V1_2 = android::hardware::nfc::V1_2;

std::mutex preDiscoverLock;
std::condition_variable preDiscoverDone;
bool preDiscoverPending = false;

V1_0::NfcStatus toHidl(const Status& status)
{
    return status.isOk() ? V1_0::NfcStatus::OK : V1_0::NfcStatus::FAILED;
}

V1_1::NfcEvent toHidl(aidl::NfcEvent event)
{
    if (event == aidl::NfcEvent::HCI_NETWORK_RESET)
        return V1_1::NfcEvent::HCI_NETWORK_RESET;

    if (event == aidl::NfcEvent::ERROR)
        return static_cast<V1_1::NfcEvent>(V1_0::NfcEvent::ERROR);

    return static_cast<V1_1::NfcEvent>(event);
}

class ClientCallback : public aidl::BnNfcClientCallback
{
  public:
    explicit ClientCallback(const sp<V1_0::INfcClientCallback>& callback)
        : _callback(callback), _callback11(V1_1::INfcClientCallback::castFrom(callback))
    {}

    Status sendData(const std::vector<uint8_t>& data) override
    {
        _callback->sendData(data).isOk();

        return Status::ok();
    }

    Status sendEvent(aidl::NfcEvent event, aidl::NfcStatus status) override
    {
        if (event == aidl::NfcEvent::PRE_DISCOVER_CPLT)
        {
            std::lock_guard<std::mutex> lock(preDiscoverLock);

            if (preDiscoverPending)
            {
                preDiscoverPending = false;
                preDiscoverDone.notify_all();

                return Status::ok();
            }
        }

        V1_1::NfcEvent hidlEvent = toHidl(event);
        auto hidlStatus = static_cast<V1_0::NfcStatus>(status);

        if (_callback11 != nullptr)
            _callback11->sendEvent_1_1(hidlEvent, hidlStatus).isOk();
        else if (hidlEvent != V1_1::NfcEvent::HCI_NETWORK_RESET)
            _callback->sendEvent(static_cast<V1_0::NfcEvent>(hidlEvent), hidlStatus).isOk();

        return Status::ok();
    }

  private:
    sp<V1_0::INfcClientCallback> _callback;
    sp<V1_1::INfcClientCallback> _callback11;
};

class Nfc : public V1_2::INfc
{
  public:
    explicit Nfc(const sp<aidl::INfc>& nfc) : _nfc(nfc) {}

    Return<V1_0::NfcStatus> open(const sp<V1_0::INfcClientCallback>& callback) override
    {
        return toHidl(_nfc->open(new ClientCallback(callback)));
    }

    Return<V1_0::NfcStatus> open_1_1(const sp<V1_1::INfcClientCallback>& callback) override { return open(callback); }

    Return<uint32_t> write(const hidl_vec<uint8_t>& data) override
    {
        int32_t written = 0;
        _nfc->write(data, &written);

        return written;
    }

    Return<V1_0::NfcStatus> coreInitialized(const hidl_vec<uint8_t>&) override
    {
        return toHidl(_nfc->coreInitialized());
    }

    Return<V1_0::NfcStatus> prediscover() override
    {
        std::unique_lock<std::mutex> lock(preDiscoverLock);
        preDiscoverPending = true;
        lock.unlock();

        Status status = _nfc->preDiscover();

        lock.lock();
        preDiscoverDone.wait_for(lock, std::chrono::seconds(1), [] { return !preDiscoverPending; });
        preDiscoverPending = false;

        return toHidl(status);
    }

    Return<V1_0::NfcStatus> close() override { return toHidl(_nfc->close(aidl::NfcCloseType::DISABLE)); }

    Return<V1_0::NfcStatus> closeForPowerOffCase() override
    {
        return toHidl(_nfc->close(aidl::NfcCloseType::HOST_SWITCHED_OFF));
    }

    Return<V1_0::NfcStatus> controlGranted() override { return V1_0::NfcStatus::OK; }
    Return<V1_0::NfcStatus> powerCycle() override { return toHidl(_nfc->powerCycle()); }

    Return<void> factoryReset() override
    {
        _nfc->factoryReset();

        return Void();
    }

    Return<void> getConfig(getConfig_cb cb) override
    {
        cb(config().v1_1);

        return Void();
    }

    Return<void> getConfig_1_2(getConfig_1_2_cb cb) override
    {
        cb(config());

        return Void();
    }

  private:
    sp<aidl::INfc> _nfc;

    V1_2::NfcConfig config()
    {
        aidl::NfcConfig in;
        _nfc->getConfig(&in);

        V1_2::NfcConfig out = {};
        V1_1::NfcConfig& base = out.v1_1;
        base.nfaPollBailOutMode = in.nfaPollBailOutMode;
        base.presenceCheckAlgorithm = static_cast<V1_1::PresenceCheckAlgorithm>(in.presenceCheckAlgorithm);
        base.nfaProprietaryCfg.protocol18092Active = in.nfaProprietaryCfg.protocol18092Active;
        base.nfaProprietaryCfg.protocolBPrime = in.nfaProprietaryCfg.protocolBPrime;
        base.nfaProprietaryCfg.protocolDual = in.nfaProprietaryCfg.protocolDual;
        base.nfaProprietaryCfg.protocol15693 = in.nfaProprietaryCfg.protocol15693;
        base.nfaProprietaryCfg.protocolKovio = in.nfaProprietaryCfg.protocolKovio;
        base.nfaProprietaryCfg.protocolMifare = in.nfaProprietaryCfg.protocolMifare;
        base.nfaProprietaryCfg.discoveryPollKovio = in.nfaProprietaryCfg.discoveryPollKovio;
        base.nfaProprietaryCfg.discoveryPollBPrime = in.nfaProprietaryCfg.discoveryPollBPrime;
        base.nfaProprietaryCfg.discoveryListenBPrime = in.nfaProprietaryCfg.discoveryListenBPrime;
        base.defaultOffHostRoute = in.defaultOffHostRoute;
        base.defaultOffHostRouteFelica = in.defaultOffHostRouteFelica;
        base.defaultSystemCodeRoute = in.defaultSystemCodeRoute;
        base.defaultSystemCodePowerState = in.defaultSystemCodePowerState;
        base.defaultRoute = in.defaultRoute;
        base.offHostESEPipeId = in.offHostESEPipeId;
        base.offHostSIMPipeId = in.offHostSIMPipeId;
        base.maxIsoDepTransceiveLength = in.maxIsoDepTransceiveLength;
        base.hostWhitelist = in.hostAllowlist;
        out.offHostRouteUicc = in.offHostRouteUicc;
        out.offHostRouteEse = in.offHostRouteEse;
        out.defaultIsoDepRoute = in.defaultIsoDepRoute;

        return out;
    }
};
}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    sp<aidl::INfc> hal = android::waitForVintfService<aidl::INfc>();
    if (hal == nullptr)
        return 1;

    sp<shiba::DeathHandler> death = new shiba::DeathHandler();

    if (android::IInterface::asBinder(hal)->linkToDeath(death) != android::OK)
        return 1;

    sp<Nfc> service = new Nfc(hal);
    if (service->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
