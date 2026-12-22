#include "../include/DeathHandler.h"

#include <android/hardware/drm/1.2/ICryptoPlugin.h>
#include <android/hardware/drm/1.2/IDrmPlugin.h>
#include <android/hardware/drm/1.2/IDrmPluginListener.h>
#include <android/hardware/drm/1.3/ICryptoFactory.h>
#include <android/hardware/drm/1.3/IDrmFactory.h>
#include <android/hardware/drm/BnDrmPluginListener.h>
#include <android/hardware/drm/ICryptoPlugin.h>
#include <android/hardware/drm/IDrmFactory.h>
#include <android/hardware/drm/IDrmPlugin.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>

#include <unistd.h>

namespace shiba
{
namespace
{
using android::sp;
using android::binder::Status;
using android::hardware::hidl_array;
using android::hardware::hidl_handle;
using android::hardware::hidl_memory;
using android::hardware::hidl_string;
using android::hardware::hidl_vec;
using android::hardware::Return;
using android::hardware::Void;

namespace aidl = android::hardware::drm;
namespace V1_0 = android::hardware::drm::V1_0;
namespace V1_1 = android::hardware::drm::V1_1;
namespace V1_2 = android::hardware::drm::V1_2;
namespace V1_3 = android::hardware::drm::V1_3;

constexpr int32_t kDefaultLevel = 6;

int32_t code(const Status& status)
{
    if (status.isOk())
        return 0;

    if (status.exceptionCode() == Status::EX_SERVICE_SPECIFIC)
        return status.serviceSpecificErrorCode();

    return static_cast<int32_t>(V1_0::Status::ERROR_DRM_UNKNOWN);
}

V1_2::Status status12(const Status& status)
{
    int32_t value = code(status);

    return static_cast<V1_2::Status>(
        value >= 0 && value <= static_cast<int32_t>(V1_2::Status::ERROR_DRM_RESOURCE_CONTENTION) ? value : 12);
}

V1_0::Status status10(const Status& status)
{
    int32_t value = code(status);

    return static_cast<V1_0::Status>(
        value >= 0 && value <= static_cast<int32_t>(V1_0::Status::ERROR_DRM_UNKNOWN) ? value : 12);
}

std::vector<uint8_t> toAidl(const hidl_vec<uint8_t>& in)
{
    return std::vector<uint8_t>(in.begin(), in.end());
}

template <size_t N>
std::vector<uint8_t> toAidl(const hidl_array<uint8_t, N>& in)
{
    return std::vector<uint8_t>(in.data(), in.data() + N);
}

aidl::Uuid toUuid(const hidl_array<uint8_t, 16>& in)
{
    aidl::Uuid uuid;
    uuid.uuid = toAidl(in);

    return uuid;
}

std::vector<aidl::KeyValue> toAidl(const V1_0::KeyedVector& in)
{
    std::vector<aidl::KeyValue> out(in.size());

    for (size_t i = 0; i < in.size(); i++)
    {
        out[i].key = in[i].key;
        out[i].value = in[i].value;
    }

    return out;
}

android::hardware::common::NativeHandle toAidl(const native_handle_t* handle)
{
    android::hardware::common::NativeHandle out;

    if (!handle)
        return out;

    for (int i = 0; i < handle->numFds; i++)
        out.fds.emplace_back(android::base::unique_fd(dup(handle->data[i])));

    out.ints.assign(handle->data + handle->numFds, handle->data + handle->numFds + handle->numInts);

    return out;
}

aidl::SharedBuffer toAidl(const V1_0::SharedBuffer& in)
{
    aidl::SharedBuffer out;
    out.bufferId = static_cast<int32_t>(in.bufferId);
    out.offset = static_cast<int64_t>(in.offset);
    out.size = static_cast<int64_t>(in.size);

    return out;
}

hidl_vec<V1_2::KeyStatus> toHidl(const std::vector<aidl::KeyStatus>& in)
{
    hidl_vec<V1_2::KeyStatus> out(in.size());

    for (size_t i = 0; i < in.size(); i++)
    {
        out[i].keyId = in[i].keyId;
        out[i].type = static_cast<V1_2::KeyStatusType>(in[i].type);
    }

    return out;
}

class Listener : public aidl::BnDrmPluginListener
{
    sp<V1_0::IDrmPluginListener> _listener;
    sp<V1_2::IDrmPluginListener> _listener12;

  public:
    explicit Listener(const sp<V1_0::IDrmPluginListener>& listener)
        : _listener(listener), _listener12(V1_2::IDrmPluginListener::castFrom(listener))
    {}

    Status onEvent(int32_t eventType, const std::vector<uint8_t>& sessionId, const std::vector<uint8_t>& data) override
    {
        _listener->sendEvent(static_cast<V1_0::EventType>(eventType), sessionId, data);

        return Status::ok();
    }

    Status onExpirationUpdate(const std::vector<uint8_t>& sessionId, int64_t expiryTimeInMS) override
    {
        _listener->sendExpirationUpdate(sessionId, expiryTimeInMS);

        return Status::ok();
    }

    Status onKeysChange(const std::vector<uint8_t>& sessionId, const std::vector<aidl::KeyStatus>& keyStatusList,
                        bool hasNewUsableKey) override
    {
        if (_listener12)
        {
            _listener12->sendKeysChange_1_2(sessionId, toHidl(keyStatusList), hasNewUsableKey);

            return Status::ok();
        }

        hidl_vec<V1_0::KeyStatus> keys(keyStatusList.size());

        for (size_t i = 0; i < keys.size(); i++)
        {
            keys[i].keyId = keyStatusList[i].keyId;
            keys[i].type = static_cast<V1_0::KeyStatusType>(
                std::min(keyStatusList[i].type, static_cast<int32_t>(V1_0::KeyStatusType::INTERNALERROR)));
        }

        _listener->sendKeysChange(sessionId, keys, hasNewUsableKey);

        return Status::ok();
    }

    Status onSessionLostState(const std::vector<uint8_t>& sessionId) override
    {
        if (_listener12)
            _listener12->sendSessionLostState(sessionId);

        return Status::ok();
    }
};

class DrmPlugin : public V1_2::IDrmPlugin
{
    sp<aidl::IDrmPlugin> _plugin;

    template <typename R, typename C>
    Return<void> keyRequest(const hidl_vec<uint8_t>& scope, const hidl_vec<uint8_t>& initData,
                            const hidl_string& mimeType, V1_0::KeyType keyType,
                            const V1_0::KeyedVector& optionalParameters, C convert)
    {
        aidl::KeyRequest request;
        Status status = _plugin->getKeyRequest(toAidl(scope), toAidl(initData), mimeType, static_cast<int32_t>(keyType),
                                               toAidl(optionalParameters), &request);
        convert(status, request);

        return Void();
    }

  public:
    explicit DrmPlugin(const sp<aidl::IDrmPlugin>& plugin) : _plugin(plugin) {}

    Return<void> openSession(openSession_cb hidl_cb) override
    {
        std::vector<uint8_t> session;
        Status status = _plugin->openSession(kDefaultLevel, &session);
        hidl_cb(status10(status), session);

        return Void();
    }

    Return<V1_0::Status> closeSession(const hidl_vec<uint8_t>& sessionId) override
    {
        return status10(_plugin->closeSession(toAidl(sessionId)));
    }

    Return<void> getKeyRequest(const hidl_vec<uint8_t>& scope, const hidl_vec<uint8_t>& initData,
                               const hidl_string& mimeType, V1_0::KeyType keyType,
                               const V1_0::KeyedVector& optionalParameters, getKeyRequest_cb hidl_cb) override
    {
        return keyRequest<void>(scope, initData, mimeType, keyType, optionalParameters,
                                [&](const Status& status, const aidl::KeyRequest& request)
                                {
                                    hidl_cb(status10(status), request.request,
                                            static_cast<V1_0::KeyRequestType>(std::min(request.requestType, 2)),
                                            request.defaultUrl);
                                });
    }

    Return<void> provideKeyResponse(const hidl_vec<uint8_t>& scope, const hidl_vec<uint8_t>& response,
                                    provideKeyResponse_cb hidl_cb) override
    {
        aidl::KeySetId keySetId;
        Status status = _plugin->provideKeyResponse(toAidl(scope), toAidl(response), &keySetId);
        hidl_cb(status10(status), keySetId.keySetId);

        return Void();
    }

    Return<V1_0::Status> removeKeys(const hidl_vec<uint8_t>& sessionId) override
    {
        return status10(_plugin->removeKeys(toAidl(sessionId)));
    }

    Return<V1_0::Status> restoreKeys(const hidl_vec<uint8_t>& sessionId, const hidl_vec<uint8_t>& keySetId) override
    {
        aidl::KeySetId id;
        id.keySetId = toAidl(keySetId);

        return status10(_plugin->restoreKeys(toAidl(sessionId), id));
    }

    Return<void> queryKeyStatus(const hidl_vec<uint8_t>& sessionId, queryKeyStatus_cb hidl_cb) override
    {
        std::vector<aidl::KeyValue> values;
        Status status = _plugin->queryKeyStatus(toAidl(sessionId), &values);
        V1_0::KeyedVector out(values.size());

        for (size_t i = 0; i < values.size(); i++)
            out[i] = {values[i].key, values[i].value};

        hidl_cb(status10(status), out);

        return Void();
    }

    Return<void> getProvisionRequest(const hidl_string& certificateType, const hidl_string& certificateAuthority,
                                     getProvisionRequest_cb hidl_cb) override
    {
        aidl::ProvisionRequest request;
        Status status = _plugin->getProvisionRequest(certificateType, certificateAuthority, &request);
        hidl_cb(status10(status), request.request, request.defaultUrl);

        return Void();
    }

    Return<void> provideProvisionResponse(const hidl_vec<uint8_t>& response,
                                          provideProvisionResponse_cb hidl_cb) override
    {
        aidl::ProvideProvisionResponseResult result;
        Status status = _plugin->provideProvisionResponse(toAidl(response), &result);
        hidl_cb(status10(status), result.certificate, result.wrappedKey);

        return Void();
    }

    Return<void> getSecureStops(getSecureStops_cb hidl_cb) override
    {
        std::vector<aidl::SecureStop> stops;
        Status status = _plugin->getSecureStops(&stops);
        hidl_vec<V1_0::SecureStop> out(stops.size());

        for (size_t i = 0; i < stops.size(); i++)
            out[i].opaqueData = stops[i].opaqueData;

        hidl_cb(status10(status), out);

        return Void();
    }

    Return<void> getSecureStop(const hidl_vec<uint8_t>& secureStopId, getSecureStop_cb hidl_cb) override
    {
        aidl::SecureStopId id;
        id.secureStopId = toAidl(secureStopId);

        aidl::SecureStop stop;
        Status status = _plugin->getSecureStop(id, &stop);
        V1_0::SecureStop out;
        out.opaqueData = stop.opaqueData;
        hidl_cb(status10(status), out);

        return Void();
    }

    Return<V1_0::Status> releaseAllSecureStops() override { return status10(_plugin->releaseAllSecureStops()); }

    Return<V1_0::Status> releaseSecureStop(const hidl_vec<uint8_t>& secureStopId) override
    {
        aidl::SecureStopId id;
        id.secureStopId = toAidl(secureStopId);

        return status10(_plugin->releaseSecureStop(id));
    }

    Return<void> getPropertyString(const hidl_string& propertyName, getPropertyString_cb hidl_cb) override
    {
        std::string value;
        Status status = _plugin->getPropertyString(propertyName, &value);
        hidl_cb(status10(status), value);

        return Void();
    }

    Return<void> getPropertyByteArray(const hidl_string& propertyName, getPropertyByteArray_cb hidl_cb) override
    {
        std::vector<uint8_t> value;
        Status status = _plugin->getPropertyByteArray(propertyName, &value);
        hidl_cb(status10(status), value);

        return Void();
    }

    Return<V1_0::Status> setPropertyString(const hidl_string& propertyName, const hidl_string& value) override
    {
        return status10(_plugin->setPropertyString(propertyName, value));
    }

    Return<V1_0::Status> setPropertyByteArray(const hidl_string& propertyName, const hidl_vec<uint8_t>& value) override
    {
        return status10(_plugin->setPropertyByteArray(propertyName, toAidl(value)));
    }

    Return<V1_0::Status> setCipherAlgorithm(const hidl_vec<uint8_t>& sessionId, const hidl_string& algorithm) override
    {
        return status10(_plugin->setCipherAlgorithm(toAidl(sessionId), algorithm));
    }

    Return<V1_0::Status> setMacAlgorithm(const hidl_vec<uint8_t>& sessionId, const hidl_string& algorithm) override
    {
        return status10(_plugin->setMacAlgorithm(toAidl(sessionId), algorithm));
    }

    Return<void> encrypt(const hidl_vec<uint8_t>& sessionId, const hidl_vec<uint8_t>& keyId,
                         const hidl_vec<uint8_t>& input, const hidl_vec<uint8_t>& iv, encrypt_cb hidl_cb) override
    {
        std::vector<uint8_t> output;
        Status status = _plugin->encrypt(toAidl(sessionId), toAidl(keyId), toAidl(input), toAidl(iv), &output);
        hidl_cb(status10(status), output);

        return Void();
    }

    Return<void> decrypt(const hidl_vec<uint8_t>& sessionId, const hidl_vec<uint8_t>& keyId,
                         const hidl_vec<uint8_t>& input, const hidl_vec<uint8_t>& iv, decrypt_cb hidl_cb) override
    {
        std::vector<uint8_t> output;
        Status status = _plugin->decrypt(toAidl(sessionId), toAidl(keyId), toAidl(input), toAidl(iv), &output);
        hidl_cb(status10(status), output);

        return Void();
    }

    Return<void> sign(const hidl_vec<uint8_t>& sessionId, const hidl_vec<uint8_t>& keyId,
                      const hidl_vec<uint8_t>& message, sign_cb hidl_cb) override
    {
        std::vector<uint8_t> signature;
        Status status = _plugin->sign(toAidl(sessionId), toAidl(keyId), toAidl(message), &signature);
        hidl_cb(status10(status), signature);

        return Void();
    }

    Return<void> verify(const hidl_vec<uint8_t>& sessionId, const hidl_vec<uint8_t>& keyId,
                        const hidl_vec<uint8_t>& message, const hidl_vec<uint8_t>& signature,
                        verify_cb hidl_cb) override
    {
        bool match = false;
        Status status = _plugin->verify(toAidl(sessionId), toAidl(keyId), toAidl(message), toAidl(signature), &match);
        hidl_cb(status10(status), match);

        return Void();
    }

    Return<void> signRSA(const hidl_vec<uint8_t>& sessionId, const hidl_string& algorithm,
                         const hidl_vec<uint8_t>& message, const hidl_vec<uint8_t>& wrappedkey,
                         signRSA_cb hidl_cb) override
    {
        std::vector<uint8_t> signature;
        Status status = _plugin->signRSA(toAidl(sessionId), algorithm, toAidl(message), toAidl(wrappedkey), &signature);
        hidl_cb(status10(status), signature);

        return Void();
    }

    Return<void> setListener(const sp<V1_0::IDrmPluginListener>& listener) override
    {
        _plugin->setListener(listener ? new Listener(listener) : nullptr);

        return Void();
    }

    Return<void> sendEvent(V1_0::EventType, const hidl_vec<uint8_t>&, const hidl_vec<uint8_t>&) override
    {
        return Void();
    }

    Return<void> sendExpirationUpdate(const hidl_vec<uint8_t>&, int64_t) override { return Void(); }
    Return<void> sendKeysChange(const hidl_vec<uint8_t>&, const hidl_vec<V1_0::KeyStatus>&, bool) override
    {
        return Void();
    }

    Return<void> openSession_1_1(V1_1::SecurityLevel securityLevel, openSession_1_1_cb hidl_cb) override
    {
        std::vector<uint8_t> session;
        Status status = _plugin->openSession(static_cast<int32_t>(securityLevel), &session);
        hidl_cb(status10(status), session);

        return Void();
    }

    Return<void> getKeyRequest_1_1(const hidl_vec<uint8_t>& scope, const hidl_vec<uint8_t>& initData,
                                   const hidl_string& mimeType, V1_0::KeyType keyType,
                                   const V1_0::KeyedVector& optionalParameters, getKeyRequest_1_1_cb hidl_cb) override
    {
        return keyRequest<void>(scope, initData, mimeType, keyType, optionalParameters,
                                [&](const Status& status, const aidl::KeyRequest& request)
                                {
                                    hidl_cb(status10(status), request.request,
                                            static_cast<V1_1::KeyRequestType>(std::min(request.requestType, 5)),
                                            request.defaultUrl);
                                });
    }

    Return<void> getHdcpLevels(getHdcpLevels_cb hidl_cb) override
    {
        aidl::HdcpLevels levels;
        Status status = _plugin->getHdcpLevels(&levels);
        auto clamp = [](int32_t level) { return static_cast<V1_1::HdcpLevel>(level > 6 ? 5 : level); };
        hidl_cb(status10(status), clamp(levels.connectedLevel), clamp(levels.maxLevel));

        return Void();
    }

    Return<void> getNumberOfSessions(getNumberOfSessions_cb hidl_cb) override
    {
        aidl::NumberOfSessions sessions;
        Status status = _plugin->getNumberOfSessions(&sessions);
        hidl_cb(status10(status), sessions.currentSessions, sessions.maxSessions);

        return Void();
    }

    Return<void> getSecurityLevel(const hidl_vec<uint8_t>& sessionId, getSecurityLevel_cb hidl_cb) override
    {
        int32_t level = 0;
        Status status = _plugin->getSecurityLevel(toAidl(sessionId), &level);
        hidl_cb(status10(status), static_cast<V1_1::SecurityLevel>(level > 5 ? 0 : level));

        return Void();
    }

    Return<void> getMetrics(getMetrics_cb hidl_cb) override
    {
        std::vector<aidl::DrmMetricGroup> groups;
        Status status = _plugin->getMetrics(&groups);
        hidl_vec<V1_1::DrmMetricGroup> out(groups.size());

        for (size_t g = 0; g < groups.size(); g++)
        {
            out[g].metrics.resize(groups[g].metrics.size());

            for (size_t m = 0; m < groups[g].metrics.size(); m++)
            {
                const auto& in = groups[g].metrics[m];
                auto& metric = out[g].metrics[m];
                metric.name = in.name;
                metric.attributes.resize(in.attributes.size());

                for (size_t i = 0; i < in.attributes.size(); i++)
                {
                    auto& attribute = metric.attributes[i];
                    attribute.name = in.attributes[i].name;
                    attribute.type = static_cast<V1_1::DrmMetricGroup::ValueType>(in.attributes[i].value.tag);
                    attribute.int64Value = in.attributes[i].value.int64;
                    attribute.doubleValue = in.attributes[i].value.real;
                    attribute.stringValue = in.attributes[i].value.string;
                }

                metric.values.resize(in.values.size());

                for (size_t i = 0; i < in.values.size(); i++)
                {
                    auto& value = metric.values[i];
                    value.componentName = in.values[i].name;
                    value.type = static_cast<V1_1::DrmMetricGroup::ValueType>(in.values[i].value.tag);
                    value.int64Value = in.values[i].value.int64;
                    value.doubleValue = in.values[i].value.real;
                    value.stringValue = in.values[i].value.string;
                }
            }
        }

        hidl_cb(status10(status), out);

        return Void();
    }

    Return<void> getSecureStopIds(getSecureStopIds_cb hidl_cb) override
    {
        std::vector<aidl::SecureStopId> ids;
        Status status = _plugin->getSecureStopIds(&ids);
        hidl_vec<hidl_vec<uint8_t>> out(ids.size());

        for (size_t i = 0; i < ids.size(); i++)
            out[i] = ids[i].secureStopId;

        hidl_cb(status10(status), out);

        return Void();
    }

    Return<V1_0::Status> releaseSecureStops(const V1_1::SecureStopRelease& ssRelease) override
    {
        aidl::OpaqueData data;
        data.opaqueData = toAidl(ssRelease.opaqueData);

        return status10(_plugin->releaseSecureStops(data));
    }

    Return<V1_0::Status> removeSecureStop(const hidl_vec<uint8_t>& secureStopId) override
    {
        aidl::SecureStopId id;
        id.secureStopId = toAidl(secureStopId);

        return status10(_plugin->removeSecureStop(id));
    }

    Return<V1_0::Status> removeAllSecureStops() override { return status10(_plugin->removeAllSecureStops()); }

    Return<void> getOfflineLicenseKeySetIds(getOfflineLicenseKeySetIds_cb hidl_cb) override
    {
        std::vector<aidl::KeySetId> ids;
        Status status = _plugin->getOfflineLicenseKeySetIds(&ids);
        hidl_vec<hidl_vec<uint8_t>> out(ids.size());

        for (size_t i = 0; i < ids.size(); i++)
            out[i] = ids[i].keySetId;

        hidl_cb(status10(status), out);

        return Void();
    }

    Return<V1_0::Status> removeOfflineLicense(const hidl_vec<uint8_t>& keySetId) override
    {
        aidl::KeySetId id;
        id.keySetId = toAidl(keySetId);

        return status10(_plugin->removeOfflineLicense(id));
    }

    Return<void> getOfflineLicenseState(const hidl_vec<uint8_t>& keySetId, getOfflineLicenseState_cb hidl_cb) override
    {
        aidl::KeySetId id;
        id.keySetId = toAidl(keySetId);

        int32_t state = 0;
        Status status = _plugin->getOfflineLicenseState(id, &state);
        hidl_cb(status10(status), static_cast<V1_2::OfflineLicenseState>(state));

        return Void();
    }

    Return<void> getKeyRequest_1_2(const hidl_vec<uint8_t>& scope, const hidl_vec<uint8_t>& initData,
                                   const hidl_string& mimeType, V1_0::KeyType keyType,
                                   const V1_0::KeyedVector& optionalParameters, getKeyRequest_1_2_cb hidl_cb) override
    {
        return keyRequest<void>(scope, initData, mimeType, keyType, optionalParameters,
                                [&](const Status& status, const aidl::KeyRequest& request)
                                {
                                    hidl_cb(status12(status), request.request,
                                            static_cast<V1_1::KeyRequestType>(std::min(request.requestType, 5)),
                                            request.defaultUrl);
                                });
    }

    Return<void> getProvisionRequest_1_2(const hidl_string& certificateType, const hidl_string& certificateAuthority,
                                         getProvisionRequest_1_2_cb hidl_cb) override
    {
        aidl::ProvisionRequest request;
        Status status = _plugin->getProvisionRequest(certificateType, certificateAuthority, &request);
        hidl_cb(status12(status), request.request, request.defaultUrl);

        return Void();
    }

    Return<void> getHdcpLevels_1_2(getHdcpLevels_1_2_cb hidl_cb) override
    {
        aidl::HdcpLevels levels;
        Status status = _plugin->getHdcpLevels(&levels);
        hidl_cb(status12(status), static_cast<V1_2::HdcpLevel>(levels.connectedLevel),
                static_cast<V1_2::HdcpLevel>(levels.maxLevel));

        return Void();
    }

    Return<void> sendSessionLostState(const hidl_vec<uint8_t>&) override { return Void(); }
    Return<void> sendKeysChange_1_2(const hidl_vec<uint8_t>&, const hidl_vec<V1_2::KeyStatus>&, bool) override
    {
        return Void();
    }
};

class CryptoPlugin : public V1_2::ICryptoPlugin
{
    sp<aidl::ICryptoPlugin> _plugin;

  public:
    explicit CryptoPlugin(const sp<aidl::ICryptoPlugin>& plugin) : _plugin(plugin) {}

    Return<bool> requiresSecureDecoderComponent(const hidl_string& mime) override
    {
        bool required = false;
        _plugin->requiresSecureDecoderComponent(mime, &required);

        return required;
    }

    Return<void> notifyResolution(uint32_t width, uint32_t height) override
    {
        _plugin->notifyResolution(static_cast<int32_t>(width), static_cast<int32_t>(height));

        return Void();
    }

    Return<V1_0::Status> setMediaDrmSession(const hidl_vec<uint8_t>& sessionId) override
    {
        return status10(_plugin->setMediaDrmSession(toAidl(sessionId)));
    }

    Return<void> setSharedBufferBase(const hidl_memory& base, uint32_t bufferId) override
    {
        aidl::SharedBuffer buffer;
        buffer.bufferId = static_cast<int32_t>(bufferId);
        buffer.size = static_cast<int64_t>(base.size());
        buffer.handle = toAidl(base.handle());
        _plugin->setSharedBufferBase(buffer);

        return Void();
    }

    Return<void> decrypt(bool secure, const hidl_array<uint8_t, 16>& keyId, const hidl_array<uint8_t, 16>& iv,
                         V1_0::Mode mode, const V1_0::Pattern& pattern, const hidl_vec<V1_0::SubSample>& subSamples,
                         const V1_0::SharedBuffer& source, uint64_t offset, const V1_0::DestinationBuffer& destination,
                         decrypt_cb hidl_cb) override
    {
        return decrypt_1_2(secure, keyId, iv, mode, pattern, subSamples, source, offset, destination,
                           [&](V1_2::Status status, uint32_t bytesWritten, const hidl_string& detailedError)
                           {
                               hidl_cb(static_cast<V1_0::Status>(
                                           static_cast<uint32_t>(status) > 12 ? 12 : static_cast<uint32_t>(status)),
                                       bytesWritten, detailedError);
                           });
    }

    Return<void> decrypt_1_2(bool secure, const hidl_array<uint8_t, 16>& keyId, const hidl_array<uint8_t, 16>& iv,
                             V1_0::Mode mode, const V1_0::Pattern& pattern, const hidl_vec<V1_0::SubSample>& subSamples,
                             const V1_0::SharedBuffer& source, uint64_t offset,
                             const V1_0::DestinationBuffer& destination, decrypt_1_2_cb hidl_cb) override
    {
        aidl::DecryptArgs args;
        args.secure = secure;
        args.keyId = toAidl(keyId);
        args.iv = toAidl(iv);
        args.mode = static_cast<int32_t>(mode);
        args.pattern.encryptBlocks = static_cast<int32_t>(pattern.encryptBlocks);
        args.pattern.skipBlocks = static_cast<int32_t>(pattern.skipBlocks);
        args.subSamples.resize(subSamples.size());

        for (size_t i = 0; i < subSamples.size(); i++)
        {
            args.subSamples[i].numBytesOfClearData = static_cast<int32_t>(subSamples[i].numBytesOfClearData);
            args.subSamples[i].numBytesOfEncryptedData = static_cast<int32_t>(subSamples[i].numBytesOfEncryptedData);
        }

        args.source = toAidl(source);
        args.offset = static_cast<int64_t>(offset);

        if (destination.type == V1_0::BufferType::NATIVE_HANDLE)
        {
            args.destination.tag = aidl::DestinationBuffer::secureMemory;
            args.destination.secure = toAidl(destination.secureMemory.getNativeHandle());
        }
        else
        {
            args.destination.tag = aidl::DestinationBuffer::nonsecureMemory;
            args.destination.nonsecure = toAidl(destination.nonsecureMemory);
        }

        int32_t bytesWritten = 0;
        Status status = _plugin->decrypt(args, &bytesWritten);
        hidl_cb(status12(status), status.isOk() ? static_cast<uint32_t>(bytesWritten) : 0,
                status.isOk() ? "" : status.exceptionMessage().string());

        return Void();
    }
};

class DrmFactory : public V1_3::IDrmFactory
{
    sp<aidl::IDrmFactory> _factory;

    aidl::CryptoSchemes schemes()
    {
        aidl::CryptoSchemes schemes;
        _factory->getSupportedCryptoSchemes(&schemes);

        return schemes;
    }

  public:
    explicit DrmFactory(const sp<aidl::IDrmFactory>& factory) : _factory(factory) {}

    Return<bool> isCryptoSchemeSupported(const hidl_array<uint8_t, 16>& uuid) override
    {
        for (const auto& scheme : schemes().uuids)
            if (scheme.uuid == toAidl(uuid))
                return true;

        return false;
    }

    Return<bool> isContentTypeSupported(const hidl_string& mimeType) override
    {
        for (const auto& type : schemes().mimeTypes)
            if (type.mime == mimeType)
                return true;

        return false;
    }

    Return<void> createPlugin(const hidl_array<uint8_t, 16>& uuid, const hidl_string& appPackageName,
                              createPlugin_cb hidl_cb) override
    {
        sp<aidl::IDrmPlugin> plugin;
        Status status = _factory->createDrmPlugin(toUuid(uuid), appPackageName, &plugin);
        if (!status.isOk() || !plugin)
        {
            hidl_cb(status.isOk() ? V1_0::Status::ERROR_DRM_CANNOT_HANDLE : status10(status), nullptr);

            return Void();
        }

        hidl_cb(V1_0::Status::OK, new DrmPlugin(plugin));

        return Void();
    }

    Return<bool> isCryptoSchemeSupported_1_2(const hidl_array<uint8_t, 16>& uuid, const hidl_string& mimeType,
                                             V1_1::SecurityLevel securityLevel) override
    {
        if (!isCryptoSchemeSupported(uuid))
            return false;

        if (mimeType.empty())
            return true;

        for (const auto& type : schemes().mimeTypes)
            if (type.mime == mimeType && static_cast<int32_t>(securityLevel) >= type.minLevel &&
                static_cast<int32_t>(securityLevel) <= type.maxLevel)
                return true;

        return securityLevel == V1_1::SecurityLevel::UNKNOWN && isContentTypeSupported(mimeType);
    }

    Return<void> getSupportedCryptoSchemes(getSupportedCryptoSchemes_cb hidl_cb) override
    {
        auto uuids = schemes().uuids;
        hidl_vec<hidl_array<uint8_t, 16>> out(uuids.size());

        for (size_t i = 0; i < uuids.size(); i++)
            if (uuids[i].uuid.size() == 16)
                memcpy(out[i].data(), uuids[i].uuid.data(), 16);
        hidl_cb(out);

        return Void();
    }
};

class CryptoFactory : public V1_3::ICryptoFactory
{
    sp<aidl::IDrmFactory> _factory;

  public:
    explicit CryptoFactory(const sp<aidl::IDrmFactory>& factory) : _factory(factory) {}

    Return<bool> isCryptoSchemeSupported(const hidl_array<uint8_t, 16>& uuid) override
    {
        aidl::CryptoSchemes schemes;
        _factory->getSupportedCryptoSchemes(&schemes);

        for (const auto& scheme : schemes.uuids)
            if (scheme.uuid == toAidl(uuid))
                return true;

        return false;
    }

    Return<void> createPlugin(const hidl_array<uint8_t, 16>& uuid, const hidl_vec<uint8_t>& initData,
                              createPlugin_cb hidl_cb) override
    {
        sp<aidl::ICryptoPlugin> plugin;
        Status status = _factory->createCryptoPlugin(toUuid(uuid), toAidl(initData), &plugin);
        if (!status.isOk() || !plugin)
        {
            hidl_cb(status.isOk() ? V1_0::Status::ERROR_DRM_CANNOT_HANDLE : status10(status), nullptr);

            return Void();
        }

        hidl_cb(V1_0::Status::OK, new CryptoPlugin(plugin));

        return Void();
    }
};
}
}

int main()
{
    android::ProcessState::self()->setThreadPoolMaxThreadCount(4);
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(4, true);

    int registered = 0;
    android::sp<shiba::DeathHandler> death = new shiba::DeathHandler();

    for (const char* instance : {"widevine", "clearkey"})
    {
        auto factory = android::waitForVintfService<android::hardware::drm::IDrmFactory>(android::String16(instance));
        if (!factory)
            continue;

        android::IInterface::asBinder(factory)->linkToDeath(death);

        android::sp<shiba::V1_3::IDrmFactory> drm = new shiba::DrmFactory(factory);
        android::sp<shiba::V1_3::ICryptoFactory> crypto = new shiba::CryptoFactory(factory);

        if (drm->registerAsService(instance) == android::OK && crypto->registerAsService(instance) == android::OK)
            registered++;
    }

    if (!registered)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
