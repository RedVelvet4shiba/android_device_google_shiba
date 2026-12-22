#include <android/hardware/keymaster/4.1/IKeymasterDevice.h>
#include <android/hardware/security/keymint/IKeyMintDevice.h>
#include <android/hardware/security/secureclock/ISecureClock.h>
#include <android/hardware/security/sharedsecret/ISharedSecret.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>
#include <hwbinder/IPCThreadState.h>
#include <log/log.h>
#include <map>

#include "Conversion.h"

namespace
{
using namespace android::hardware;
using namespace V4_0;
using android::sp;
using android::binder::Status;
using Bytes = std::vector<uint8_t>;
using Blob = hidl_vec<uint8_t>;
using Params = hidl_vec<KeyParameter>;
using MintParams = std::vector<KMV1::KeyParameter>;
using Operation = sp<KMV1::IKeyMintOperation>;

namespace ss = android::hardware::security::sharedsecret;
namespace sc = android::hardware::security::secureclock;

ErrorCode error(const Status& status)
{
    if (status.isOk())
        return ErrorCode::OK;

    if (status.exceptionCode() == Status::EX_SERVICE_SPECIFIC && status.serviceSpecificErrorCode() < 0)
        return static_cast<ErrorCode>(status.serviceSpecificErrorCode());

    return ErrorCode::SECURE_HW_COMMUNICATION_FAILED;
}

std::optional<MintParams> toMint(const Params& params)
{
    MintParams result;

    for (const auto& p : params)
    {
        if (p.tag == static_cast<Tag>(V4_0::KM_TAG_FBE_ICE))
        {
            if (!p.f.boolValue)
                return std::nullopt;

            result.push_back(KMV1::makeKeyParameter(KMV1::TAG_STORAGE_KEY));
            continue;
        }

        auto converted = convertKeyParameterFromLegacy(p);
        if (converted.tag == KMV1::Tag::INVALID)
            return std::nullopt;

        result.push_back(std::move(converted));
    }

    return result;
}

void addMintDefaults(MintParams& params)
{
    std::optional<KMV1::Algorithm> algorithm;
    bool curve = false, notBefore = false, notAfter = false;
    int32_t size = 256;

    for (const auto& p : params)
    {
        curve |= p.tag == KMV1::Tag::EC_CURVE;
        notBefore |= p.tag == KMV1::Tag::CERTIFICATE_NOT_BEFORE;
        notAfter |= p.tag == KMV1::Tag::CERTIFICATE_NOT_AFTER;

        if (auto v = KMV1::authorizationValue(KMV1::TAG_ALGORITHM, p))
            algorithm = v->get();

        if (auto v = KMV1::authorizationValue(KMV1::TAG_KEY_SIZE, p))
            size = v->get();
    }

    if (algorithm != KMV1::Algorithm::EC && algorithm != KMV1::Algorithm::RSA)
        return;

    if (!notBefore)
        params.push_back(KMV1::makeKeyParameter(KMV1::TAG_CERTIFICATE_NOT_BEFORE, int64_t{0}));

    if (!notAfter)
        params.push_back(KMV1::makeKeyParameter(KMV1::TAG_CERTIFICATE_NOT_AFTER, int64_t{253402300799000}));

    if (algorithm != KMV1::Algorithm::EC || curve)
        return;

    static const std::map<int32_t, KMV1::EcCurve> curves = {
        {224, KMV1::EcCurve::P_224}, {256, KMV1::EcCurve::P_256}, {384, KMV1::EcCurve::P_384}, {521, KMV1::EcCurve::P_521}};
    auto match = curves.find(size);
    if (match != curves.end())
        params.push_back(KMV1::makeKeyParameter(KMV1::TAG_EC_CURVE, match->second));
}

Params toLegacy(const MintParams& params)
{
    std::vector<KeyParameter> result;

    for (const auto& p : params)
    {
        auto converted = convertKeyParameterToLegacy(p);
        if (converted.tag != Tag::INVALID)
            result.push_back(std::move(converted));
    }

    return result;
}

KeyCharacteristics characteristics(const std::vector<KMV1::KeyCharacteristics>& entries)
{
    KeyCharacteristics result;

    for (const auto& entry : entries)
    {
        if (entry.securityLevel == KMV1::SecurityLevel::SOFTWARE ||
            entry.securityLevel == KMV1::SecurityLevel::KEYSTORE)
        {
            result.softwareEnforced = toLegacy(entry.authorizations);
        }
        else
        {
            result.hardwareEnforced = toLegacy(entry.authorizations);
        }
    }

    return result;
}

std::unique_ptr<KMV1::HardwareAuthToken> auth(const HardwareAuthToken& token)
{
    if (token.mac.size() == 0)
        return nullptr;

    auto result = std::make_unique<KMV1::HardwareAuthToken>();
    result->challenge = token.challenge;
    result->userId = token.userId;
    result->authenticatorId = token.authenticatorId;
    result->authenticatorType = static_cast<KMV1::HardwareAuthenticatorType>(token.authenticatorType);
    result->timestamp.milliSeconds = token.timestamp;
    result->mac = token.mac;

    return result;
}

std::unique_ptr<sc::TimeStampToken> timestamp(const VerificationToken& token)
{
    if (token.mac.size() == 0)
        return nullptr;

    auto result = std::make_unique<sc::TimeStampToken>();
    result->challenge = token.challenge;
    result->timestamp.milliSeconds = token.timestamp;
    result->mac = token.mac;

    return result;
}

class KeyMintBridge final : public V4_1::IKeymasterDevice
{
    sp<KMV1::IKeyMintDevice> device;
    sp<ss::ISharedSecret> secret;
    KMV1::KeyMintHardwareInfo info;
    using Handle = std::pair<uid_t, uint64_t>;

    std::map<Handle, Operation> operations;

    Handle handle(uint64_t challenge) { return {IPCThreadState::self()->getCallingUid(), challenge}; }

  public:
    bool start(const char* instance, KMV1::SecurityLevel expected)
    {
        android::String16 name(instance);
        device = android::waitForVintfService<KMV1::IKeyMintDevice>(name);
        secret = android::waitForVintfService<ss::ISharedSecret>(name);
        if (!device || !secret || !device->getHardwareInfo(&info).isOk() || info.securityLevel != expected)
            return false;

        return registerAsService(instance) == android::OK;
    }

    Return<void> getHardwareInfo(getHardwareInfo_cb cb) override
    {
        cb(convert(info.securityLevel), info.keyMintName, info.keyMintAuthorName);

        return Void();
    }

    Return<void> getHmacSharingParameters(getHmacSharingParameters_cb cb) override
    {
        ss::SharedSecretParameters params;
        auto rc = error(secret->getSharedSecretParameters(&params));
        HmacSharingParameters result{};

        if (rc == ErrorCode::OK)
        {
            if (params.nonce.size() != result.nonce.size())
            {
                rc = ErrorCode::INVALID_ARGUMENT;
            }
            else
            {
                result.seed = params.seed;
                std::copy(params.nonce.begin(), params.nonce.end(), result.nonce.data());
            }
        }

        cb(rc, result);

        return Void();
    }

    Return<void> computeSharedHmac(const hidl_vec<HmacSharingParameters>& params, computeSharedHmac_cb cb) override
    {
        std::vector<ss::SharedSecretParameters> input(params.size());

        for (size_t i = 0; i < params.size(); ++i)
        {
            input[i].seed = params[i].seed;
            input[i].nonce.assign(params[i].nonce.data(), params[i].nonce.data() + params[i].nonce.size());
        }

        Bytes output;
        auto rc = error(secret->computeSharedSecret(input, &output));
        cb(rc, output);

        return Void();
    }

    Return<void> verifyAuthorization(uint64_t challenge, const Params&, const HardwareAuthToken&,
                                     verifyAuthorization_cb cb) override
    {
        if (info.securityLevel != KMV1::SecurityLevel::TRUSTED_ENVIRONMENT)
        {
            cb(ErrorCode::UNIMPLEMENTED, {});

            return Void();
        }

        auto clock = android::waitForVintfService<sc::ISecureClock>();
        sc::TimeStampToken stamp;
        auto rc =
            clock ? error(clock->generateTimeStamp(challenge, &stamp)) : ErrorCode::SECURE_HW_COMMUNICATION_FAILED;

        VerificationToken result{};

        if (rc == ErrorCode::OK)
        {
            result.challenge = stamp.challenge;
            result.timestamp = stamp.timestamp.milliSeconds;
            result.securityLevel = SecurityLevel::TRUSTED_ENVIRONMENT;
            result.mac = stamp.mac;
        }

        cb(rc, result);

        return Void();
    }

    Return<ErrorCode> addRngEntropy(const Blob& data) override { return error(device->addRngEntropy(data)); }

    Return<void> generateKey(const Params& params, generateKey_cb cb) override
    {
        ALOGI("Shiba KeyMint generateKey entered");

        auto input = toMint(params);
        if (input)
            addMintDefaults(*input);
        KMV1::KeyCreationResult result;
        ALOGI("Shiba KeyMint generateKey converted %d", input.has_value());

        auto rc = input ? error(device->generateKey(*input, nullptr, &result)) : ErrorCode::INVALID_TAG;
        ALOGI("Shiba KeyMint generateKey status %d", static_cast<int>(rc));
        cb(rc, result.keyBlob, characteristics(result.keyCharacteristics));
        ALOGI("Shiba KeyMint generateKey replied");

        return Void();
    }

    Return<void> importKey(const Params& params, KeyFormat format, const Blob& data, importKey_cb cb) override
    {
        auto input = toMint(params);
        if (input)
            addMintDefaults(*input);
        KMV1::KeyCreationResult result;
        auto rc = input ? error(device->importKey(*input, static_cast<KMV1::KeyFormat>(format), data, nullptr, &result))
                        : ErrorCode::INVALID_TAG;
        cb(rc, result.keyBlob, characteristics(result.keyCharacteristics));

        return Void();
    }

    Return<void> importWrappedKey(const Blob& wrapped, const Blob& wrapping, const Blob& mask, const Params& params,
                                  uint64_t password, uint64_t biometric, importWrappedKey_cb cb) override
    {
        auto input = toMint(params);
        KMV1::KeyCreationResult result;
        auto rc = input ? error(device->importWrappedKey(wrapped, wrapping, mask, *input, password, biometric, &result))
                        : ErrorCode::INVALID_TAG;
        cb(rc, result.keyBlob, characteristics(result.keyCharacteristics));

        return Void();
    }

    Return<void> getKeyCharacteristics(const Blob& blob, const Blob& client, const Blob& data,
                                       getKeyCharacteristics_cb cb) override
    {
        std::vector<KMV1::KeyCharacteristics> result;
        auto rc = error(device->getKeyCharacteristics(blob, client, data, &result));
        cb(rc, characteristics(result));

        return Void();
    }

    Return<void> exportKey(KeyFormat format, const Blob& blob, const Blob& client, const Blob& data,
                           exportKey_cb cb) override
    {
        ALOGI("Shiba KeyMint exportKey entered");

        Bytes output;
        auto rc = ErrorCode::UNSUPPORTED_KEY_FORMAT;

        if (format == KeyFormat::RAW && client.size() == 0 && data.size() == 0)
            rc = error(device->convertStorageKeyToEphemeral(blob, &output));

        ALOGI("Shiba KeyMint exportKey status %d", static_cast<int>(rc));
        cb(rc, output);

        return Void();
    }

    Return<void> attestKey(const Blob&, const Params&, attestKey_cb cb) override
    {
        cb(ErrorCode::UNIMPLEMENTED, {});

        return Void();
    }

    Return<void> upgradeKey(const Blob& blob, const Params& params, upgradeKey_cb cb) override
    {
        auto input = toMint(params);
        Bytes output;
        auto rc = input ? error(device->upgradeKey(blob, *input, &output)) : ErrorCode::INVALID_TAG;
        cb(rc, output);

        return Void();
    }

    Return<ErrorCode> deleteKey(const Blob& blob) override { return error(device->deleteKey(blob)); }
    Return<ErrorCode> deleteAllKeys() override { return error(device->deleteAllKeys()); }
    Return<ErrorCode> destroyAttestationIds() override { return error(device->destroyAttestationIds()); }

    Return<void> begin(KeyPurpose purpose, const Blob& key, const Params& params, const HardwareAuthToken& token,
                       begin_cb cb) override
    {
        ALOGI("Shiba KeyMint begin entered");

        auto input = toMint(params);
        KMV1::BeginResult result;
        auto rc =
            input ? error(device->begin(convert(purpose), key, *input, auth(token), &result)) : ErrorCode::INVALID_TAG;
        ALOGI("Shiba KeyMint begin status %d", static_cast<int>(rc));

        if (rc != ErrorCode::OK || !result.operation)
        {
            cb(rc == ErrorCode::OK ? ErrorCode::UNKNOWN_ERROR : rc, {}, 0);

            return Void();
        }

        uint64_t id = result.challenge;
        if (!id)
            arc4random_buf(&id, sizeof(id));

        if (!operations.emplace(handle(id), result.operation).second)
        {
            result.operation->abort();
            cb(ErrorCode::TOO_MANY_OPERATIONS, {}, 0);

            return Void();
        }

        cb(rc, toLegacy(result.params), id);

        return Void();
    }

    Return<void> update(uint64_t id, const Params& params, const Blob& input, const HardwareAuthToken& token,
                        const VerificationToken& time, update_cb cb) override
    {
        ALOGI("Shiba KeyMint update entered");

        auto it = operations.find(handle(id));
        if (it == operations.end())
        {
            cb(ErrorCode::INVALID_OPERATION_HANDLE, 0, {}, {});

            return Void();
        }

        Bytes output;
        auto rc = ErrorCode::OK;

        for (const auto& p : params)
        {
            if (p.tag != Tag::ASSOCIATED_DATA)
            {
                rc = ErrorCode::INVALID_TAG;
                break;
            }

            rc = error(it->second->updateAad(p.blob, auth(token), timestamp(time)));
            if (rc != ErrorCode::OK)
                break;
        }

        if (rc == ErrorCode::OK && input.size() != 0)
            rc = error(it->second->update(input, auth(token), timestamp(time), &output));

        if (rc != ErrorCode::OK)
        {
            it->second->abort();
            operations.erase(it);
        }

        ALOGI("Shiba KeyMint update status %d", static_cast<int>(rc));
        cb(rc, rc == ErrorCode::OK ? input.size() : 0, {}, output);

        return Void();
    }

    Return<void> finish(uint64_t id, const Params& params, const Blob& input, const Blob& signature,
                        const HardwareAuthToken& token, const VerificationToken& time, finish_cb cb) override
    {
        ALOGI("Shiba KeyMint finish entered");

        auto it = operations.find(handle(id));
        if (it == operations.end())
        {
            cb(ErrorCode::INVALID_OPERATION_HANDLE, {}, {});

            return Void();
        }

        auto op = it->second;
        operations.erase(it);

        std::unique_ptr<Bytes> confirmation;

        for (const auto& p : params)
        {
            if (p.tag != Tag::CONFIRMATION_TOKEN || confirmation)
            {
                op->abort();
                cb(ErrorCode::INVALID_TAG, {}, {});

                return Void();
            }

            confirmation = std::make_unique<Bytes>(p.blob);
        }

        Bytes output;
        auto rc = error(op->finish(input.size() == 0 ? nullptr : std::make_unique<Bytes>(input),
                                   signature.size() == 0 ? nullptr : std::make_unique<Bytes>(signature), auth(token),
                                   timestamp(time), confirmation, &output));
        ALOGI("Shiba KeyMint finish status %d", static_cast<int>(rc));
        cb(rc, {}, output);

        return Void();
    }

    Return<ErrorCode> abort(uint64_t id) override
    {
        auto it = operations.find(handle(id));
        if (it == operations.end())
            return ErrorCode::INVALID_OPERATION_HANDLE;

        auto op = it->second;
        operations.erase(it);

        return error(op->abort());
    }

    Return<V4_1::ErrorCode> deviceLocked(bool passwordOnly, const VerificationToken& token) override
    {
        return static_cast<V4_1::ErrorCode>(error(device->deviceLocked(passwordOnly, timestamp(token))));
    }

    Return<V4_1::ErrorCode> earlyBootEnded() override
    {
        return static_cast<V4_1::ErrorCode>(error(device->earlyBootEnded()));
    }
};
}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    android::sp<KeyMintBridge> tee = new KeyMintBridge;

    if (!tee->start("default", KMV1::SecurityLevel::TRUSTED_ENVIRONMENT))
        return 1;

    android::hardware::joinRpcThreadpool();

    return 1;
}
