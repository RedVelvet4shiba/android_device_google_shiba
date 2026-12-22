#include "Camera.h"

#include <android/hardware/camera/device/3.5/ICameraDeviceCallback.h>
#include <android/hardware/camera/device/BnCameraDeviceCallback.h>
#include <fmq/MessageQueue.h>

#include <mutex>

namespace shiba
{
using android::hardware::GrantorDescriptor;
using android::hardware::MQDescriptorSync;
using android::hardware::common::NativeHandle;
using android::hardware::common::fmq::MQDescriptor;
using Queue = android::hardware::MessageQueue<uint8_t, android::hardware::kSynchronizedReadWrite>;

NativeHandle toAidl(const hidl_handle& handle)
{
    NativeHandle out;

    if (!handle.getNativeHandle())
        return out;

    for (int i = 0; i < handle->numFds; i++)
        out.fds.emplace_back(android::base::unique_fd(dup(handle->data[i])));

    out.ints.assign(handle->data + handle->numFds, handle->data + handle->numFds + handle->numInts);

    return out;
}

native_handle_t* copyHandle(const NativeHandle& handle)
{
    if (handle.fds.empty() && handle.ints.empty())
        return nullptr;

    auto* out = native_handle_create(handle.fds.size(), handle.ints.size());
    if (!out)
        return nullptr;

    for (size_t i = 0; i < handle.fds.size(); i++)
    {
        out->data[i] = dup(handle.fds[i].get());
        if (out->data[i] < 0)
        {
            out->numFds = i;
            native_handle_close(out);
            native_handle_delete(out);

            return nullptr;
        }
    }

    std::copy(handle.ints.begin(), handle.ints.end(), out->data + out->numFds);

    return out;
}

std::unique_ptr<Queue> openQueue(const MQDescriptor& desc)
{
    if (desc.quantum != 1 || desc.grantors.empty())
        return nullptr;

    std::vector<GrantorDescriptor> grantors;

    for (const auto& g : desc.grantors)
        grantors.push_back(
            {0, static_cast<uint32_t>(g.fdIndex), static_cast<uint32_t>(g.offset), static_cast<uint64_t>(g.extent)});

    auto* handle = copyHandle(desc.handle);
    if (!handle)
        return nullptr;

    auto queue = std::make_unique<Queue>(MQDescriptorSync<uint8_t>(grantors, handle, 1), false);

    return queue->isValid() ? std::move(queue) : nullptr;
}

device::StreamBuffer toAidl(const v32::StreamBuffer& in)
{
    device::StreamBuffer out;
    out.streamId = in.streamId;
    out.bufferId = in.bufferId;
    out.status = static_cast<int32_t>(in.status);
    out.buffer = toAidl(in.buffer);
    out.acquireFence = toAidl(in.acquireFence);
    out.releaseFence = toAidl(in.releaseFence);

    return out;
}

v32::StreamBuffer toHidl(const device::StreamBuffer& in)
{
    v32::StreamBuffer out{};
    out.streamId = in.streamId;
    out.bufferId = in.bufferId;
    out.status = static_cast<v32::BufferStatus>(in.status);
    out.buffer.setTo(copyHandle(in.buffer), true);
    out.acquireFence.setTo(copyHandle(in.acquireFence), true);
    out.releaseFence.setTo(copyHandle(in.releaseFence), true);

    return out;
}

device::StreamConfiguration toAidl(const v34::StreamConfiguration& config, int32_t counter)
{
    device::StreamConfiguration out{};
    out.operationMode = static_cast<int32_t>(config.operationMode);
    out.streamConfigCounter = counter;
    out.sessionParams.metadata = config.sessionParams;
    out.streams.resize(config.streams.size());

    for (size_t i = 0; i < config.streams.size(); i++)
    {
        const auto& stream = config.streams[i];
        const auto& in = stream.v3_2;
        auto& dst = out.streams[i];
        dst.id = in.id;
        dst.streamType = static_cast<int32_t>(in.streamType);
        dst.width = in.width;
        dst.height = in.height;
        dst.format = static_cast<int32_t>(in.format);
        dst.usage = in.usage;
        dst.dataSpace = in.dataSpace;
        dst.rotation = static_cast<int32_t>(in.rotation);
        dst.physicalCameraId = stream.physicalCameraId.c_str();
        dst.bufferSize = stream.bufferSize;
        dst.groupId = -1;
        dst.sensorPixelModesUsed = {0};
        dst.dynamicRangeProfile = 1;
        dst.useCase = 0;
        dst.colorSpace = -1;
    }

    return out;
}

class DeviceCallback : public device::BnCameraDeviceCallback
{
    sp<v35::ICameraDeviceCallback> _callback;
    std::unique_ptr<Queue> _source;
    Queue _results{1 << 20};
    std::mutex _lock;

    bool metadata(const std::vector<uint8_t>& in, int64_t size, hidl_vec<uint8_t>& out, uint64_t& fmqSize)
    {
        std::vector<uint8_t> bytes;

        if (size)
        {
            if (!_source || size < 0 || static_cast<uint64_t>(size) > _source->availableToRead())
                return false;

            bytes.resize(size);

            if (!_source->read(bytes.data(), size))
                return false;
        }
        else
            bytes = in;

        if (!filterMetadata(bytes))
            return false;

        if (!bytes.empty() && _results.isValid() && _results.write(bytes.data(), bytes.size()))
            fmqSize = bytes.size();
        else
            out = bytes;

        return true;
    }

  public:
    explicit DeviceCallback(const sp<v35::ICameraDeviceCallback>& callback) : _callback(callback) {}

    void setSource(const MQDescriptor& desc) { _source = openQueue(desc); }
    const Queue& results() const { return _results; }

    BinderStatus notify(const std::vector<device::NotifyMsg>& messages) override
    {
        hidl_vec<v32::NotifyMsg> out(messages.size());

        for (size_t i = 0; i < messages.size(); i++)
        {
            const auto& msg = messages[i];
            if (msg.tag == 0)
            {
                out[i].type = v32::MsgType::ERROR;
                out[i].msg.error = {static_cast<uint32_t>(msg.error.frameNumber), msg.error.errorStreamId,
                                    static_cast<v32::ErrorCode>(msg.error.errorCode)};
            }
            else
            {
                out[i].type = v32::MsgType::SHUTTER;
                out[i].msg.shutter = {static_cast<uint32_t>(msg.shutter.frameNumber),
                                      static_cast<uint64_t>(msg.shutter.timestamp)};
            }
        }

        _callback->notify(out).isOk();

        return BinderStatus::ok();
    }

    BinderStatus processCaptureResult(const std::vector<device::CaptureResult>& results) override
    {
        std::lock_guard<std::mutex> guard(_lock);
        hidl_vec<v34::CaptureResult> out(results.size());

        for (size_t i = 0; i < results.size(); i++)
        {
            const auto& in = results[i];
            auto& dst = out[i].v3_2;
            dst.frameNumber = in.frameNumber;
            dst.partialResult = in.partialResult;
            dst.inputBuffer = toHidl(in.inputBuffer);
            dst.outputBuffers.resize(in.outputBuffers.size());

            for (size_t j = 0; j < in.outputBuffers.size(); j++)
                dst.outputBuffers[j] = toHidl(in.outputBuffers[j]);

            if (!metadata(in.result.metadata, in.fmqResultSize, dst.result, dst.fmqResultSize))
                return BinderStatus::fromExceptionCode(BinderStatus::EX_ILLEGAL_ARGUMENT);

            auto& physical = out[i].physicalCameraMetadata;
            physical.resize(in.physicalCameraMetadata.size());

            for (size_t j = 0; j < physical.size(); j++)
            {
                const auto& src = in.physicalCameraMetadata[j];
                physical[j].physicalCameraId = src.physicalCameraId;

                if (!metadata(src.metadata.metadata, src.fmqMetadataSize, physical[j].metadata,
                              physical[j].fmqMetadataSize))
                    return BinderStatus::fromExceptionCode(BinderStatus::EX_ILLEGAL_ARGUMENT);
            }
        }

        _callback->processCaptureResult_3_4(out).isOk();

        return BinderStatus::ok();
    }

    BinderStatus requestStreamBuffers(const std::vector<device::BufferRequest>& requests,
                                      std::vector<device::StreamBufferRet>* buffers, int32_t* status) override
    {
        hidl_vec<v35::BufferRequest> in(requests.size());

        for (size_t i = 0; i < requests.size(); i++)
            in[i] = {requests[i].streamId, static_cast<uint32_t>(requests[i].numBuffersRequested)};

        *status = static_cast<int32_t>(v35::BufferRequestStatus::FAILED_UNKNOWN);
        _callback
            ->requestStreamBuffers(in,
                                   [&](auto code, const auto& responses)
                                   {
                                       *status = static_cast<int32_t>(code);
                                       buffers->resize(responses.size());

                                       for (size_t i = 0; i < responses.size(); i++)
                                       {
                                           auto& out = (*buffers)[i];
                                           out.streamId = responses[i].streamId;

                                           const auto& val = responses[i].val;
                                           if (val.getDiscriminator() ==
                                               v35::StreamBuffersVal::hidl_discriminator::error)
                                               out.val.error = static_cast<int32_t>(val.error());
                                           else
                                           {
                                               out.val.tag = 1;

                                               for (const auto& buffer : val.buffers())
                                                   out.val.buffers.push_back(toAidl(buffer));
                                           }
                                       }
                                   })
            .isOk();

        return BinderStatus::ok();
    }

    BinderStatus returnStreamBuffers(const std::vector<device::StreamBuffer>& buffers) override
    {
        hidl_vec<v32::StreamBuffer> out(buffers.size());

        for (size_t i = 0; i < buffers.size(); i++)
            out[i] = toHidl(buffers[i]);

        _callback->returnStreamBuffers(out).isOk();

        return BinderStatus::ok();
    }
};

class Session : public v35::ICameraDeviceSession
{
    sp<device::ICameraDeviceSession> _session;
    sp<DeviceCallback> _callback;
    std::unique_ptr<Queue> _requests;
    uint32_t _counter = 0;
    int32_t _inputWidth = 0;
    int32_t _inputHeight = 0;

    static v34::StreamConfiguration upgrade(const v32::StreamConfiguration& config)
    {
        v34::StreamConfiguration out{};
        out.operationMode = config.operationMode;
        out.streams.resize(config.streams.size());

        for (size_t i = 0; i < config.streams.size(); i++)
            out.streams[i].v3_2 = config.streams[i];

        return out;
    }

  public:
    Session(const sp<device::ICameraDeviceSession>& session, const sp<DeviceCallback>& callback)
        : _session(session), _callback(callback)
    {
        MQDescriptor requests, results;

        if (_session->getCaptureRequestMetadataQueue(&requests).isOk())
            _requests = openQueue(requests);

        if (_session->getCaptureResultMetadataQueue(&results).isOk())
            _callback->setSource(results);
    }

    Return<void> getCaptureRequestMetadataQueue(getCaptureRequestMetadataQueue_cb cb) override
    {
        if (_requests)
            cb(*_requests->getDesc());
        else
            cb({});

        return Void();
    }

    Return<void> getCaptureResultMetadataQueue(getCaptureResultMetadataQueue_cb cb) override
    {
        if (_callback->results().isValid())
            cb(*_callback->results().getDesc());
        else
            cb({});

        return Void();
    }

    Return<void> constructDefaultRequestSettings(v32::RequestTemplate type,
                                                 constructDefaultRequestSettings_cb cb) override
    {
        device::CameraMetadata settings;
        auto status = toHidl(_session->constructDefaultRequestSettings(static_cast<int32_t>(type), &settings));

        if (!filterMetadata(settings.metadata))
            status = Status::INTERNAL_ERROR;

        cb(status, settings.metadata);

        return Void();
    }

    Return<void> configureStreams(const v32::StreamConfiguration& config, configureStreams_cb cb) override
    {
        return configureStreams_3_3(config, [&](Status status, const v33::HalStreamConfiguration& result)
        {
            v32::HalStreamConfiguration out;
            out.streams.resize(result.streams.size());

            for (size_t i = 0; i < out.streams.size(); i++)
                out.streams[i] = result.streams[i].v3_2;

            cb(status, out);
        });
    }

    Return<void> configureStreams_3_3(const v32::StreamConfiguration& config, configureStreams_3_3_cb cb) override
    {
        return configureStreams_3_4(upgrade(config), [&](Status status, const v34::HalStreamConfiguration& result)
        {
            v33::HalStreamConfiguration out;
            out.streams.resize(result.streams.size());

            for (size_t i = 0; i < out.streams.size(); i++)
                out.streams[i] = result.streams[i].v3_3;

            cb(status, out);
        });
    }

    Return<void> configureStreams_3_4(const v34::StreamConfiguration& config, configureStreams_3_4_cb cb) override
    {
        return configureStreams_3_5({config, ++_counter}, cb);
    }

    Return<void> configureStreams_3_5(const v35::StreamConfiguration& config, configureStreams_3_5_cb cb) override
    {
        auto requested = toAidl(config.v3_4, config.streamConfigCounter);
        std::vector<device::HalStream> streams;
        auto status = _session->configureStreams(requested, &streams);
        if (status.isOk())
        {
            _inputWidth = _inputHeight = 0;

            for (const auto& stream : requested.streams)
            {
                if (stream.streamType != static_cast<int32_t>(v32::StreamType::INPUT))
                    continue;

                _inputWidth = stream.width;
                _inputHeight = stream.height;
            }
        }

        v34::HalStreamConfiguration out;
        out.streams.resize(streams.size());

        for (size_t i = 0; i < streams.size(); i++)
        {
            const auto& src = streams[i];
            auto& dst = out.streams[i].v3_3.v3_2;
            dst.id = src.id;
            dst.overrideFormat = static_cast<decltype(dst.overrideFormat)>(src.overrideFormat);
            dst.producerUsage = src.producerUsage;
            dst.consumerUsage = src.consumerUsage;
            dst.maxBuffers = src.maxBuffers;
            out.streams[i].v3_3.overrideDataSpace = src.overrideDataSpace;
            out.streams[i].physicalCameraId = src.physicalCameraId;
        }

        cb(toHidl(status), out);

        return Void();
    }

    Return<void> processCaptureRequest(const hidl_vec<v32::CaptureRequest>& requests,
                                       const hidl_vec<v32::BufferCache>& caches, processCaptureRequest_cb cb) override
    {
        hidl_vec<v34::CaptureRequest> upgraded(requests.size());

        for (size_t i = 0; i < requests.size(); i++)
            upgraded[i].v3_2 = requests[i];

        return processCaptureRequest_3_4(upgraded, caches, cb);
    }

    Return<void> processCaptureRequest_3_4(const hidl_vec<v34::CaptureRequest>& requests,
                                           const hidl_vec<v32::BufferCache>& caches,
                                           processCaptureRequest_3_4_cb cb) override
    {
        std::vector<device::CaptureRequest> out(requests.size());
        std::vector<device::BufferCache> removed(caches.size());

        for (size_t i = 0; i < caches.size(); i++)
        {
            removed[i].streamId = caches[i].streamId;
            removed[i].bufferId = caches[i].bufferId;
        }

        for (size_t i = 0; i < requests.size(); i++)
        {
            const auto& src = requests[i].v3_2;
            auto& dst = out[i];
            dst.frameNumber = src.frameNumber;
            dst.fmqSettingsSize = src.fmqSettingsSize;
            dst.settings.metadata = src.settings;
            dst.inputBuffer = toAidl(src.inputBuffer);
            dst.inputWidth = src.inputBuffer.streamId < 0 ? 0 : _inputWidth;
            dst.inputHeight = src.inputBuffer.streamId < 0 ? 0 : _inputHeight;

            for (const auto& buffer : src.outputBuffers)
                dst.outputBuffers.push_back(toAidl(buffer));

            for (const auto& physical : requests[i].physicalCameraSettings)
            {
                auto& setting = dst.physicalCameraSettings.emplace_back();
                setting.fmqSettingsSize = physical.fmqSettingsSize;
                setting.physicalCameraId = physical.physicalCameraId.c_str();
                setting.settings.metadata = physical.settings;
            }
        }

        int32_t processed = 0;
        auto status = _session->processCaptureRequest(out, removed, &processed);
        cb(toHidl(status), processed);

        return Void();
    }

    Return<void> signalStreamFlush(const hidl_vec<int32_t>& ids, uint32_t counter) override
    {
        _session->signalStreamFlush(ids, counter);

        return Void();
    }

    Return<void> isReconfigurationRequired(const hidl_vec<uint8_t>& before, const hidl_vec<uint8_t>& after,
                                           isReconfigurationRequired_cb cb) override
    {
        device::CameraMetadata oldParams, newParams;
        oldParams.metadata = before;
        newParams.metadata = after;

        bool required = true;
        auto status = _session->isReconfigurationRequired(oldParams, newParams, &required);
        cb(toHidl(status), required);

        return Void();
    }

    Return<Status> flush() override { return toHidl(_session->flush()); }

    Return<void> close() override
    {
        _session->close();

        return Void();
    }
};

Status openSession(const sp<device::ICameraDevice>& camera, const sp<v32::ICameraDeviceCallback>& callback,
                   sp<v32::ICameraDeviceSession>* session)
{
    auto client = v35::ICameraDeviceCallback::castFrom(callback).withDefault(nullptr);
    if (!client)
        return Status::ILLEGAL_ARGUMENT;

    sp<DeviceCallback> bridge = new DeviceCallback(client);
    sp<device::ICameraDeviceSession> remote;
    auto status = camera->open(bridge, &remote);
    if (!status.isOk())
        return toHidl(status);

    if (!remote)
        return Status::INTERNAL_ERROR;

    *session = new Session(remote, bridge);

    return Status::OK;
}
}
