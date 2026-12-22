#include <android/hardware/biometrics/fingerprint/2.2/IBiometricsFingerprint.h>
#include <android/hardware/biometrics/fingerprint/2.2/IBiometricsFingerprintClientCallback.h>
#include <android/hardware/biometrics/fingerprint/BnSessionCallback.h>
#include <android/hardware/biometrics/fingerprint/IFingerprint.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <endian.h>
#include <hardware/hw_auth_token.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>
#include <utils/SystemClock.h>
#include <vendor/lineage/biometrics/fingerprint/inscreen/1.0/IFingerprintInscreen.h>

#include <algorithm>
#include <condition_variable>
#include <mutex>

namespace
{
using android::sp;
using android::binder::Status;
using android::hardware::hidl_array;
using android::hardware::hidl_string;
using android::hardware::hidl_vec;
using android::hardware::Return;
using android::hardware::Void;

namespace aidl = android::hardware::biometrics::fingerprint;
namespace common = android::hardware::biometrics::common;
namespace keymaster = android::hardware::keymaster;
namespace V2_1 = android::hardware::biometrics::fingerprint::V2_1;
namespace V2_2 = android::hardware::biometrics::fingerprint::V2_2;
namespace inscreen = vendor::lineage::biometrics::fingerprint::inscreen::V1_0;
using V2_1::RequestStatus;

constexpr uint64_t kDeviceId = 1;
constexpr int32_t kErrorVendor = 8;
constexpr int32_t kErrorLockout = 7;
constexpr int32_t kErrorLockoutPermanent = 9;

keymaster::HardwareAuthToken toAidl(const hw_auth_token_t& in)
{
    keymaster::HardwareAuthToken out;
    out.challenge = in.challenge;
    out.userId = in.user_id;
    out.authenticatorId = in.authenticator_id;
    out.authenticatorType = be32toh(in.authenticator_type);
    out.timestamp.milliSeconds = be64toh(in.timestamp);
    out.mac.assign(in.hmac, in.hmac + sizeof(in.hmac));

    return out;
}

hidl_vec<uint8_t> toHidl(const keymaster::HardwareAuthToken& in)
{
    hw_auth_token_t out = {};
    out.version = HW_AUTH_TOKEN_VERSION;
    out.challenge = in.challenge;
    out.user_id = in.userId;
    out.authenticator_id = in.authenticatorId;
    out.authenticator_type = htobe32(in.authenticatorType);
    out.timestamp = htobe64(in.timestamp.milliSeconds);
    memcpy(out.hmac, in.mac.data(), std::min(in.mac.size(), sizeof(out.hmac)));

    hidl_vec<uint8_t> token;
    token.resize(sizeof(out));
    memcpy(token.data(), &out, sizeof(out));

    return token;
}

RequestStatus toRequestStatus(const Status& status)
{
    return status.isOk() ? RequestStatus::SYS_OK : RequestStatus::SYS_EINVAL;
}

class Fingerprint;

class SessionCallback : public aidl::BnSessionCallback
{
  public:
    explicit SessionCallback(Fingerprint* fingerprint) : _fingerprint(fingerprint) {}

    Status onChallengeGenerated(int64_t challenge) override;
    Status onChallengeRevoked(int64_t) override { return Status::ok(); }
    Status onAcquired(aidl::AcquiredInfo info, int32_t vendorCode) override;
    Status onError(aidl::Error error, int32_t vendorCode) override;
    Status onEnrollmentProgress(int32_t enrollmentId, int32_t remaining) override;
    Status onAuthenticationSucceeded(int32_t enrollmentId, const keymaster::HardwareAuthToken& hat) override;
    Status onAuthenticationFailed() override;
    Status onLockoutTimed(int64_t) override;
    Status onLockoutPermanent() override;
    Status onLockoutCleared() override { return Status::ok(); }
    Status onInteractionDetected() override { return Status::ok(); }
    Status onEnrollmentsEnumerated(const std::vector<int32_t>& enrollmentIds) override;
    Status onEnrollmentsRemoved(const std::vector<int32_t>& enrollmentIds) override;
    Status onAuthenticatorIdRetrieved(int64_t authenticatorId) override;
    Status onAuthenticatorIdInvalidated(int64_t authenticatorId) override;
    Status onSessionClosed() override { return Status::ok(); }

  private:
    Fingerprint* _fingerprint;
};

class Fingerprint : public V2_2::IBiometricsFingerprint
{
  public:
    explicit Fingerprint(const sp<aidl::IFingerprint>& hal) : _hal(hal)
    {
        std::vector<aidl::SensorProps> props;
        _hal->getSensorProps(&props);

        if (!props.empty())
            _props = props[0];

        if (!_props.sensorLocations.empty())
            _location = _props.sensorLocations[0];

        ALOGI("sensor %d type %d at %d,%d r %d touches %d illumination %d", _props.commonProps.sensorId,
              _props.sensorType, _location.sensorLocationX, _location.sensorLocationY, _location.sensorRadius,
              _props.halHandlesDisplayTouches, _props.halControlsIllumination);
    }

    Return<uint64_t> setNotify(const sp<V2_1::IBiometricsFingerprintClientCallback>& callback) override
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _callback = callback;
        _callback22 = V2_2::IBiometricsFingerprintClientCallback::castFrom(callback);

        return kDeviceId;
    }

    Return<uint64_t> preEnroll() override
    {
        return request([this] { return _session->generateChallenge(); });
    }

    Return<RequestStatus> enroll(const hidl_array<uint8_t, 69>& hat, uint32_t, uint32_t) override
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session == nullptr)
            return RequestStatus::SYS_EINVAL;

        return toRequestStatus(
            _session->enroll(toAidl(*reinterpret_cast<const hw_auth_token_t*>(hat.data())), &_cancel));
    }

    Return<RequestStatus> postEnroll() override
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session == nullptr)
            return RequestStatus::SYS_EINVAL;

        return toRequestStatus(_session->revokeChallenge(_challenge));
    }

    Return<uint64_t> getAuthenticatorId() override
    {
        return request([this] { return _session->getAuthenticatorId(); });
    }

    Return<RequestStatus> cancel() override
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_cancel == nullptr)
            return RequestStatus::SYS_OK;

        _cancel->cancel();
        _cancel = nullptr;

        return RequestStatus::SYS_OK;
    }

    Return<RequestStatus> enumerate() override
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session == nullptr)
            return RequestStatus::SYS_EINVAL;

        return toRequestStatus(_session->enumerateEnrollments());
    }

    Return<RequestStatus> remove(uint32_t, uint32_t fid) override
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session == nullptr)
            return RequestStatus::SYS_EINVAL;

        std::vector<int32_t> ids = fid == 0 ? _enrolled : std::vector<int32_t>{static_cast<int32_t>(fid)};

        return toRequestStatus(_session->removeEnrollments(ids));
    }

    Return<RequestStatus> setActiveGroup(uint32_t gid, const hidl_string&) override
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session != nullptr && _userId == static_cast<int32_t>(gid))
            return RequestStatus::SYS_OK;

        if (_session != nullptr)
            _session->close();

        _session = nullptr;
        _userId = gid;

        if (_sessionCallback == nullptr)
            _sessionCallback = new SessionCallback(this);

        return toRequestStatus(_hal->createSession(_props.commonProps.sensorId, _userId, _sessionCallback, &_session));
    }

    Return<RequestStatus> authenticate(uint64_t operationId, uint32_t) override
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session == nullptr)
            return RequestStatus::SYS_EINVAL;

        return toRequestStatus(_session->authenticate(operationId, &_cancel));
    }

    void onPress()
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session == nullptr)
            return;

        _pointer.x = _location.sensorLocationX;
        _pointer.y = _location.sensorLocationY;
        _pointer.minor = _location.sensorRadius;
        _pointer.major = _location.sensorRadius;
        _pointer.time = android::uptimeMillis();
        _pointer.gestureStart = _pointer.time;
        _session->onPointerDownWithContext(_pointer);
    }

    void onRelease()
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_session == nullptr)
            return;

        _pointer.time = android::uptimeMillis();
        _session->onPointerUpWithContext(_pointer);
    }

    const aidl::SensorLocation& location() const { return _location; }

    void onResult(int64_t value)
    {
        std::lock_guard<std::mutex> lock(_resultMutex);
        _result = value;
        _hasResult = true;
        _resultCondition.notify_all();
    }

    void onChallenge(int64_t challenge)
    {
        _challenge = challenge;
        onResult(challenge);
    }

    void onAcquired(int32_t info, int32_t vendorCode)
    {
        if (_callback22 != nullptr)
        {
            _callback22->onAcquired_2_2(kDeviceId, static_cast<V2_2::FingerprintAcquiredInfo>(info), vendorCode);

            return;
        }

        if (_callback != nullptr && info <= static_cast<int32_t>(V2_1::FingerprintAcquiredInfo::ACQUIRED_VENDOR))
            _callback->onAcquired(kDeviceId, static_cast<V2_1::FingerprintAcquiredInfo>(info), vendorCode);
    }

    void onError(int32_t error, int32_t vendorCode)
    {
        _cancel = nullptr;

        if (_callback != nullptr)
            _callback->onError(kDeviceId, static_cast<V2_1::FingerprintError>(error), vendorCode);
    }

    void onEnrollResult(int32_t fid, int32_t remaining)
    {
        if (remaining == 0)
            _cancel = nullptr;

        if (_callback != nullptr)
            _callback->onEnrollResult(kDeviceId, fid, _userId, remaining);
    }

    void onAuthenticated(int32_t fid, const hidl_vec<uint8_t>& token)
    {
        if (fid != 0)
            _cancel = nullptr;

        if (_callback != nullptr)
            _callback->onAuthenticated(kDeviceId, fid, _userId, token);
    }

    void onEnumerated(const std::vector<int32_t>& ids)
    {
        _enrolled = ids;

        if (_callback == nullptr)
            return;

        if (ids.empty())
            _callback->onEnumerate(kDeviceId, 0, _userId, 0);

        for (size_t i = 0; i < ids.size(); i++)
            _callback->onEnumerate(kDeviceId, ids[i], _userId, ids.size() - i - 1);
    }

    void onRemoved(const std::vector<int32_t>& ids)
    {
        for (int32_t id : ids)
            _enrolled.erase(std::remove(_enrolled.begin(), _enrolled.end(), id), _enrolled.end());

        if (_callback == nullptr)
            return;

        if (ids.empty())
            _callback->onRemoved(kDeviceId, 0, _userId, 0);

        for (size_t i = 0; i < ids.size(); i++)
            _callback->onRemoved(kDeviceId, ids[i], _userId, ids.size() - i - 1);
    }

  private:
    template <typename F>
    uint64_t request(F call)
    {
        std::unique_lock<std::mutex> resultLock(_resultMutex);
        _hasResult = false;
        {
            std::lock_guard<std::mutex> lock(_mutex);

            if (_session == nullptr || !call().isOk())
                return 0;
        }

        _resultCondition.wait_for(resultLock, std::chrono::seconds(2), [this] { return _hasResult; });

        return _hasResult ? _result : 0;
    }

    sp<aidl::IFingerprint> _hal;
    aidl::SensorProps _props;
    aidl::SensorLocation _location;
    aidl::PointerContext _pointer;
    sp<aidl::ISession> _session;
    sp<SessionCallback> _sessionCallback;
    sp<common::ICancellationSignal> _cancel;
    sp<V2_1::IBiometricsFingerprintClientCallback> _callback;
    sp<V2_2::IBiometricsFingerprintClientCallback> _callback22;
    std::vector<int32_t> _enrolled;
    int32_t _userId = -1;
    int64_t _challenge = 0;
    std::mutex _mutex;
    std::mutex _resultMutex;
    std::condition_variable _resultCondition;
    int64_t _result = 0;
    bool _hasResult = false;
};

Status SessionCallback::onChallengeGenerated(int64_t challenge)
{
    _fingerprint->onChallenge(challenge);

    return Status::ok();
}

Status SessionCallback::onAcquired(aidl::AcquiredInfo info, int32_t vendorCode)
{
    int32_t value = static_cast<int32_t>(info);
    if (value >= static_cast<int32_t>(aidl::AcquiredInfo::GOOD) &&
        value <= static_cast<int32_t>(aidl::AcquiredInfo::START))
        _fingerprint->onAcquired(value - 1, vendorCode);

    return Status::ok();
}

Status SessionCallback::onError(aidl::Error error, int32_t vendorCode)
{
    int32_t value = static_cast<int32_t>(error);
    _fingerprint->onError(
        value >= 1 && value <= static_cast<int32_t>(aidl::Error::UNABLE_TO_REMOVE) ? value : kErrorVendor, vendorCode);

    return Status::ok();
}

Status SessionCallback::onEnrollmentProgress(int32_t enrollmentId, int32_t remaining)
{
    _fingerprint->onEnrollResult(enrollmentId, remaining);

    return Status::ok();
}

Status SessionCallback::onAuthenticationSucceeded(int32_t enrollmentId, const keymaster::HardwareAuthToken& hat)
{
    _fingerprint->onAuthenticated(enrollmentId, toHidl(hat));

    return Status::ok();
}

Status SessionCallback::onAuthenticationFailed()
{
    _fingerprint->onAuthenticated(0, hidl_vec<uint8_t>());

    return Status::ok();
}

Status SessionCallback::onLockoutTimed(int64_t)
{
    _fingerprint->onError(kErrorLockout, 0);

    return Status::ok();
}

Status SessionCallback::onLockoutPermanent()
{
    _fingerprint->onError(kErrorLockoutPermanent, 0);

    return Status::ok();
}

Status SessionCallback::onEnrollmentsEnumerated(const std::vector<int32_t>& enrollmentIds)
{
    _fingerprint->onEnumerated(enrollmentIds);

    return Status::ok();
}

Status SessionCallback::onEnrollmentsRemoved(const std::vector<int32_t>& enrollmentIds)
{
    _fingerprint->onRemoved(enrollmentIds);

    return Status::ok();
}

Status SessionCallback::onAuthenticatorIdRetrieved(int64_t authenticatorId)
{
    _fingerprint->onResult(authenticatorId);

    return Status::ok();
}

Status SessionCallback::onAuthenticatorIdInvalidated(int64_t authenticatorId)
{
    _fingerprint->onResult(authenticatorId);

    return Status::ok();
}

class Inscreen : public inscreen::IFingerprintInscreen
{
  public:
    explicit Inscreen(const sp<Fingerprint>& fingerprint) : _fingerprint(fingerprint) {}

    Return<int32_t> getPositionX() override
    {
        return _fingerprint->location().sensorLocationX - _fingerprint->location().sensorRadius;
    }

    Return<int32_t> getPositionY() override
    {
        return _fingerprint->location().sensorLocationY - _fingerprint->location().sensorRadius;
    }

    Return<int32_t> getSize() override { return _fingerprint->location().sensorRadius * 2; }
    Return<void> onStartEnroll() override { return Void(); }
    Return<void> onFinishEnroll() override { return Void(); }

    Return<void> onPress() override
    {
        _fingerprint->onPress();

        return Void();
    }

    Return<void> onRelease() override
    {
        _fingerprint->onRelease();

        return Void();
    }

    Return<void> onShowFODView() override { return Void(); }
    Return<void> onHideFODView() override { return Void(); }
    Return<bool> handleAcquired(int32_t, int32_t) override { return false; }
    Return<bool> handleError(int32_t, int32_t) override { return false; }
    Return<void> setLongPressEnabled(bool) override { return Void(); }
    Return<int32_t> getDimAmount(int32_t) override { return 0; }
    Return<bool> shouldBoostBrightness() override { return false; }
    Return<void> setCallback(const sp<inscreen::IFingerprintInscreenCallback>&) override { return Void(); }

  private:
    sp<Fingerprint> _fingerprint;
};
}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    sp<aidl::IFingerprint> hal = android::waitForVintfService<aidl::IFingerprint>();
    if (hal == nullptr)
        return 1;

    sp<Fingerprint> fingerprint = new Fingerprint(hal);
    sp<Inscreen> fod = new Inscreen(fingerprint);
    if (fingerprint->registerAsService() != android::OK || fod->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
