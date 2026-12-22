#define LOG_TAG "shiba_audio"

#include <android/hardware/audio/core/IModule.h>
#include <android/hardware/audio/core/IStreamCommon.h>
#include <android/hardware/audio/core/IStreamIn.h>
#include <android/hardware/audio/core/IStreamOut.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <cutils/str_parms.h>
#include <fmq/MessageQueue.h>
#include <hardware/audio.h>
#include <log/log.h>

#include <map>
#include <mutex>

#include "Devices.h"

namespace
{
using android::sp;
using android::binder::Status;
using android::hardware::GrantorDescriptor;
using android::hardware::kSynchronizedReadWrite;
using android::hardware::MessageQueue;
using android::hardware::MQDescriptorSync;

namespace core = android::hardware::audio::core;
namespace audio = android::media::audio::common;
namespace fmq = android::hardware::common::fmq;

struct Command
{
    uint8_t tag;
    int32_t value;
};

static_assert(sizeof(Command) == 8);

struct Position
{
    int64_t frames;
    int64_t timeNs;
};

struct Reply
{
    int32_t status;
    int32_t fmqByteCount;
    Position observable;
    Position hardware;
    int32_t latencyMs;
    int32_t xrunFrames;
    int32_t state;
    int32_t flushFromPosition;
};

static_assert(sizeof(Reply) == 56);

enum CommandTag : uint8_t
{
    kGetStatus = 1,
    kStart = 2,
    kBurst = 3,
    kStandby = 5,
    kPause = 6,
    kFlush = 7,
};

enum State : int32_t
{
    kStateStandby = 1,
    kStateIdle = 2,
    kStateActive = 3,
    kStatePaused = 4,
    kStateDraining = 5,
    kStateDrainPaused = 6,
};

constexpr int64_t kCommandTimeoutNs = 1000000000;
constexpr int64_t kReplyTimeoutNs = 5000000000;
constexpr int32_t kOutputFlagMap[][2] = {{11, AUDIO_OUTPUT_FLAG_DIRECT_PCM},
                                         {12, AUDIO_OUTPUT_FLAG_MMAP_NOIRQ},
                                         {13, AUDIO_OUTPUT_FLAG_VOIP_RX},
                                         {14, AUDIO_OUTPUT_FLAG_INCALL_MUSIC}};

constexpr int32_t kPcmMap[][2] = {{AUDIO_FORMAT_PCM_16_BIT, 1},
                                  {AUDIO_FORMAT_PCM_32_BIT, 2},
                                  {AUDIO_FORMAT_PCM_8_24_BIT, 3},
                                  {AUDIO_FORMAT_PCM_FLOAT, 4},
                                  {AUDIO_FORMAT_PCM_24_BIT_PACKED, 5}};

using CommandQueue = MessageQueue<Command, kSynchronizedReadWrite>;
using ReplyQueue = MessageQueue<Reply, kSynchronizedReadWrite>;
using DataQueue = MessageQueue<int8_t, kSynchronizedReadWrite>;

int toErrno(const Status& status)
{
    if (status.isOk())
        return 0;

    ALOGE("%s", status.toString8().c_str());

    if (status.exceptionCode() == Status::EX_ILLEGAL_ARGUMENT)
        return -EINVAL;

    if (status.exceptionCode() == Status::EX_UNSUPPORTED_OPERATION)
        return -ENOSYS;

    return -EIO;
}

uint32_t toLegacyFlags(int32_t flags, bool output)
{
    uint32_t legacy = 0;

    for (int bit = 0; bit < 32; bit++)
    {
        if ((flags & (1 << bit)) == 0)
            continue;

        bool mapped = false;

        for (const auto& entry : kOutputFlagMap)
        {
            if (output && entry[0] == bit)
            {
                legacy |= entry[1];
                mapped = true;
            }
        }

        if (!mapped && bit < (output ? 11 : 8))
            legacy |= 1u << bit;
    }

    return legacy;
}

audio_format_t toLegacyFormat(const audio::AudioFormatDescription& format)
{
    for (const auto& entry : kPcmMap)
    {
        if (format.type == 1 && format.pcm == entry[1])
            return static_cast<audio_format_t>(entry[0]);
    }

    return AUDIO_FORMAT_INVALID;
}

bool toAidlFormat(audio_format_t format, audio::AudioFormatDescription* out)
{
    for (const auto& entry : kPcmMap)
    {
        if (entry[0] != static_cast<int32_t>(format))
            continue;

        out->type = 1;
        out->pcm = static_cast<int8_t>(entry[1]);

        return true;
    }

    return false;
}

audio_channel_mask_t toLegacyMask(const audio::AudioChannelLayout& layout, bool output)
{
    if (layout.tag == audio::AudioChannelLayout::indexMask)
        return audio_channel_mask_from_representation_and_bits(AUDIO_CHANNEL_REPRESENTATION_INDEX, layout.value);

    if (layout.tag != audio::AudioChannelLayout::layoutMask)
        return AUDIO_CHANNEL_INVALID;

    if (!output)
    {
        if (layout.value == 1)
            return AUDIO_CHANNEL_IN_MONO;

        if (layout.value == 3)
            return AUDIO_CHANNEL_IN_STEREO;

        return AUDIO_CHANNEL_INVALID;
    }

    uint32_t mask = layout.value & 0x3ffff;

    if (layout.value & (1 << 30))
        mask |= AUDIO_CHANNEL_OUT_HAPTIC_A;

    if (layout.value & (1 << 29))
        mask |= AUDIO_CHANNEL_OUT_HAPTIC_B;

    return static_cast<audio_channel_mask_t>(mask);
}

bool toAidlMask(audio_channel_mask_t mask, bool output, audio::AudioChannelLayout* out)
{
    if (audio_channel_mask_get_representation(mask) == AUDIO_CHANNEL_REPRESENTATION_INDEX)
    {
        out->tag = audio::AudioChannelLayout::indexMask;
        out->value = audio_channel_mask_get_bits(mask);

        return true;
    }

    out->tag = audio::AudioChannelLayout::layoutMask;

    if (!output)
    {
        out->value = mask == AUDIO_CHANNEL_IN_MONO ? 1 : mask == AUDIO_CHANNEL_IN_STEREO ? 3 : 0;

        return out->value != 0;
    }

    out->value = mask & 0x3ffff;

    if (mask & AUDIO_CHANNEL_OUT_HAPTIC_A)
        out->value |= 1 << 30;

    if (mask & AUDIO_CHANNEL_OUT_HAPTIC_B)
        out->value |= 1 << 29;

    return true;
}

audio_devices_t toLegacyDevice(const audio::AudioDeviceDescription& type)
{
    for (const auto& entry : kDevices)
    {
        if (entry.type == type.type && type.connection == entry.connection)
            return entry.legacy;
    }

    return AUDIO_DEVICE_NONE;
}

template <typename T>
std::unique_ptr<MessageQueue<T, kSynchronizedReadWrite>> openQueue(const fmq::MQDescriptor& desc)
{
    if (desc.quantum != static_cast<int32_t>(sizeof(T)))
    {
        ALOGE("Queue quantum %d does not match %zu", desc.quantum, sizeof(T));

        return nullptr;
    }

    std::vector<GrantorDescriptor> grantors;

    for (const auto& grantor : desc.grantors)
    {
        grantors.push_back({0, static_cast<uint32_t>(grantor.fdIndex), static_cast<uint32_t>(grantor.offset),
                            static_cast<uint64_t>(grantor.extent)});
    }

    native_handle_t* handle = native_handle_create(desc.handle.fds.size(), desc.handle.ints.size());

    for (size_t i = 0; i < desc.handle.fds.size(); i++)
        handle->data[i] = dup(desc.handle.fds[i].get());

    for (size_t i = 0; i < desc.handle.ints.size(); i++)
        handle->data[desc.handle.fds.size() + i] = desc.handle.ints[i];

    auto queue = std::make_unique<MessageQueue<T, kSynchronizedReadWrite>>(
        MQDescriptorSync<T>(grantors, handle, desc.quantum), false);

    return queue->isValid() ? std::move(queue) : nullptr;
}

struct Device;

struct Stream
{
    union
    {
        audio_stream_out out;
        audio_stream_in in;
    } base = {};

    Device* device = nullptr;
    bool output = true;
    audio_io_handle_t handle = AUDIO_IO_HANDLE_NONE;
    int32_t mixConfigId = 0;
    int32_t patchId = 0;
    int32_t aidlFlags = 0;
    uint32_t sampleRate = 0;
    audio_channel_mask_t channelMask = AUDIO_CHANNEL_NONE;
    audio_format_t format = AUDIO_FORMAT_DEFAULT;
    size_t frameSize = 0;
    size_t periodFrames = 0;
    sp<core::IStreamOut> streamOut;
    sp<core::IStreamIn> streamIn;
    sp<core::IStreamCommon> common;
    std::unique_ptr<CommandQueue> commands;
    std::unique_ptr<ReplyQueue> replies;
    std::unique_ptr<DataQueue> data;
    std::mutex lock;
    Reply last = {};
    int32_t state = kStateStandby;

    int exchange(uint8_t tag, int32_t value = 0)
    {
        Command command = {tag, value};

        if (!commands->writeBlocking(&command, 1, kCommandTimeoutNs) ||
            !replies->readBlocking(&last, 1, kReplyTimeoutNs))
        {
            ALOGE("Stream %d command %u timed out", handle, tag);

            return -ETIMEDOUT;
        }

        state = last.state;

        if (last.status != 0)
            ALOGE("Stream %d command %u failed: %d state %d", handle, tag, last.status, last.state);

        return last.status;
    }

    int standby()
    {
        std::lock_guard<std::mutex> guard(lock);

        if (commands == nullptr)
            return 0;

        if (state == kStateActive || state == kStateDraining)
            exchange(kPause);

        if (state == kStatePaused || state == kStateDrainPaused)
            exchange(kFlush);

        if (state == kStateIdle)
            exchange(kStandby);

        return 0;
    }

    int position(Position* out)
    {
        std::lock_guard<std::mutex> guard(lock);

        if (int status = exchange(kGetStatus); status != 0)
            return status;

        if (last.observable.frames < 0 || last.observable.timeNs < 0)
            return -ENODATA;

        *out = last.observable;

        return 0;
    }
};

struct Device
{
    audio_hw_device base;
    sp<core::IModule> module;
    sp<core::ITelephony> telephony;
    std::vector<audio::AudioPort> ports;
    std::map<int32_t, int32_t> deviceConfigs;
    std::map<audio_io_handle_t, Stream*> streams;
    std::mutex lock;

    const audio::AudioPort* mixPort(uint32_t flags, bool output)
    {
        const audio::AudioPort* fallback = nullptr;

        for (const auto& port : ports)
        {
            if (port.ext.tag != audio::AudioPortExt::mix || (port.flags.tag == audio::AudioIoFlags::output) != output)
                continue;

            uint32_t legacy = toLegacyFlags(port.flags.value, output);
            if (legacy == flags)
                return &port;

            if (fallback == nullptr && (output ? (legacy & AUDIO_OUTPUT_FLAG_PRIMARY) != 0 : legacy == 0))
                fallback = &port;
        }

        return fallback;
    }

    const audio::AudioPort* devicePort(audio_devices_t type, const char* address)
    {
        const audio::AudioPort* fallback = nullptr;

        for (const auto& port : ports)
        {
            if (port.ext.tag != audio::AudioPortExt::device)
                continue;

            const auto& device = port.ext.deviceExt.device;

            if (toLegacyDevice(device.type) != type)
                continue;

            if (address == nullptr || address[0] == '\0' || device.address.text == address)
                return &port;

            if (fallback == nullptr)
                fallback = &port;
        }

        return fallback;
    }

    int deviceConfig(audio_devices_t type, const char* address, int32_t* id)
    {
        const audio::AudioPort* port = devicePort(type, address);
        if (port == nullptr)
        {
            ALOGE("No port for device %#x %s", type, address == nullptr ? "" : address);

            return -EINVAL;
        }

        if (auto it = deviceConfigs.find(port->id); it != deviceConfigs.end())
        {
            *id = it->second;

            return 0;
        }

        audio::AudioPortConfig requested;
        requested.portId = port->id;
        requested.ext = port->ext;

        audio::AudioPortConfig suggested;
        bool applied = false;

        if (int status = toErrno(module->setAudioPortConfig(requested, &suggested, &applied)); status != 0)
            return status;

        if (!applied)
        {
            audio::AudioPortConfig retry;

            if (int status = toErrno(module->setAudioPortConfig(suggested, &retry, &applied)); status != 0)
                return status;

            if (!applied)
                return -EINVAL;

            suggested = std::move(retry);
        }

        deviceConfigs[port->id] = suggested.id;
        *id = suggested.id;

        return 0;
    }

    int connect(Stream* stream, const std::vector<int32_t>& devices)
    {
        core::AudioPatch requested;
        requested.id = stream->patchId;

        if (stream->output)
        {
            requested.sourcePortConfigIds = {stream->mixConfigId};
            requested.sinkPortConfigIds = devices;
        }
        else
        {
            requested.sourcePortConfigIds = devices;
            requested.sinkPortConfigIds = {stream->mixConfigId};
        }

        core::AudioPatch patch;

        if (int status = toErrno(module->setAudioPatch(requested, &patch)); status != 0)
            return status;

        stream->patchId = patch.id;

        return patch.minimumStreamBufferSizeFrames;
    }
};

Device* toDevice(const audio_hw_device* device)
{
    return reinterpret_cast<Device*>(const_cast<audio_hw_device*>(device));
}

Stream* toStream(const audio_stream* stream)
{
    return reinterpret_cast<Stream*>(const_cast<audio_stream*>(stream));
}

uint32_t getSampleRate(const audio_stream* stream)
{
    return toStream(stream)->sampleRate;
}

int setSampleRate(audio_stream*, uint32_t)
{
    return -ENOSYS;
}

size_t getBufferSize(const audio_stream* stream)
{
    return toStream(stream)->periodFrames * toStream(stream)->frameSize;
}

audio_channel_mask_t getChannels(const audio_stream* stream)
{
    return toStream(stream)->channelMask;
}

audio_format_t getFormat(const audio_stream* stream)
{
    return toStream(stream)->format;
}

int setFormat(audio_stream*, audio_format_t)
{
    return -ENOSYS;
}

int standby(audio_stream* stream)
{
    return toStream(stream)->standby();
}

int dumpStream(const audio_stream*, int)
{
    return 0;
}

int setStreamParameters(audio_stream*, const char*)
{
    return 0;
}

char* getStreamParameters(const audio_stream*, const char*)
{
    return strdup("");
}

int addEffect(const audio_stream*, effect_handle_t)
{
    return 0;
}

uint32_t getLatency(const audio_stream_out* out)
{
    Stream* stream = toStream(&out->common);
    if (stream->last.latencyMs > 0)
        return stream->last.latencyMs;

    return stream->periodFrames * 2000 / stream->sampleRate;
}

int setVolume(audio_stream_out*, float, float)
{
    return -ENOSYS;
}

ssize_t write(audio_stream_out* out, const void* buffer, size_t bytes)
{
    Stream* stream = toStream(&out->common);
    std::lock_guard<std::mutex> guard(stream->lock);

    if (stream->state == kStateStandby && stream->exchange(kStart) != 0)
        return -EIO;

    const auto* data = static_cast<const int8_t*>(buffer);
    size_t written = 0;

    while (written < bytes)
    {
        size_t count = std::min(bytes - written, stream->data->availableToWrite());

        if (count > 0 && !stream->data->write(data + written, count))
            return -EIO;

        written += count;

        if (stream->exchange(kBurst, stream->data->availableToRead()) != 0)
            return written > 0 ? written : -EIO;

        if (count == 0 && stream->last.fmqByteCount == 0)
            break;
    }

    return written;
}

int getRenderPosition(const audio_stream_out* out, uint32_t* frames)
{
    Position position;

    if (int status = toStream(&out->common)->position(&position); status != 0)
        return status;

    *frames = static_cast<uint32_t>(position.frames);

    return 0;
}

int getPresentationPosition(const audio_stream_out* out, uint64_t* frames, timespec* time)
{
    Position position;

    if (int status = toStream(&out->common)->position(&position); status != 0)
        return status;

    *frames = position.frames;
    time->tv_sec = position.timeNs / 1000000000;
    time->tv_nsec = position.timeNs % 1000000000;

    return 0;
}

void updateSourceMetadata(audio_stream_out* out, const source_metadata_t* metadata)
{
    Stream* stream = toStream(&out->common);
    android::hardware::audio::common::SourceMetadata aidl;

    for (size_t i = 0; i < metadata->track_count; i++)
    {
        android::hardware::audio::common::PlaybackTrackMetadata track;
        track.usage = metadata->tracks[i].usage;
        track.contentType = metadata->tracks[i].content_type;
        track.gain = metadata->tracks[i].gain;
        toAidlMask(stream->channelMask, true, &track.channelMask);
        aidl.tracks.push_back(track);
    }

    toErrno(stream->streamOut->updateMetadata(aidl));
}

int setGain(audio_stream_in*, float)
{
    return 0;
}

ssize_t read(audio_stream_in* in, void* buffer, size_t bytes)
{
    Stream* stream = toStream(&in->common);
    std::lock_guard<std::mutex> guard(stream->lock);

    if (stream->state == kStateStandby && stream->exchange(kStart) != 0)
        return -EIO;

    if (stream->exchange(kBurst, static_cast<int32_t>(std::min(bytes, stream->data->availableToWrite() +
                                                                          stream->data->availableToRead()))) != 0)
        return -EIO;

    size_t count = std::min(bytes, stream->data->availableToRead());

    if (count > 0 && !stream->data->read(static_cast<int8_t*>(buffer), count))
        return -EIO;

    if (count == 0)
    {
        memset(buffer, 0, bytes);

        return bytes;
    }

    return count;
}

uint32_t getInputFramesLost(audio_stream_in*)
{
    return 0;
}

int getCapturePosition(const audio_stream_in* in, int64_t* frames, int64_t* time)
{
    Position position;

    if (int status = toStream(&in->common)->position(&position); status != 0)
        return status;

    *frames = position.frames;
    *time = position.timeNs;

    return 0;
}

void updateSinkMetadata(audio_stream_in*, const sink_metadata_t*) {}

void fillCommon(audio_stream* common)
{
    common->get_sample_rate = getSampleRate;
    common->set_sample_rate = setSampleRate;
    common->get_buffer_size = getBufferSize;
    common->get_channels = getChannels;
    common->get_format = getFormat;
    common->set_format = setFormat;
    common->standby = standby;
    common->dump = dumpStream;
    common->set_parameters = setStreamParameters;
    common->get_parameters = getStreamParameters;
    common->add_audio_effect = addEffect;
    common->remove_audio_effect = addEffect;
}

int openStream(Device* device, Stream* stream, audio_io_handle_t handle, audio_devices_t devices, uint32_t flags,
               audio_config_t* config, const char* address, int32_t usecase)
{
    const audio::AudioPort* port = device->mixPort(flags, stream->output);
    if (port == nullptr)
        return -EINVAL;

    audio::AudioPortConfig requested;
    requested.portId = port->id;
    requested.sampleRate = std::make_unique<audio::Int>();
    requested.sampleRate->value = config->sample_rate;
    requested.channelMask = std::make_unique<audio::AudioChannelLayout>();
    requested.format = std::make_unique<audio::AudioFormatDescription>();
    if (!toAidlMask(config->channel_mask, stream->output, requested.channelMask.get()) ||
        !toAidlFormat(config->format, requested.format.get()))
        return -EINVAL;

    requested.flags = std::make_unique<audio::AudioIoFlags>(port->flags);
    requested.ext.tag = audio::AudioPortExt::mix;
    requested.ext.mixExt.handle = handle;
    requested.ext.mixExt.usecase.tag =
        stream->output ? audio::AudioPortMixExtUseCase::stream : audio::AudioPortMixExtUseCase::source;
    requested.ext.mixExt.usecase.value = usecase;

    audio::AudioPortConfig suggested;
    bool applied = false;

    if (int status = toErrno(device->module->setAudioPortConfig(requested, &suggested, &applied)); status != 0)
        return status;

    if (!applied)
    {
        if (suggested.sampleRate)
            config->sample_rate = suggested.sampleRate->value;

        if (suggested.channelMask)
            config->channel_mask = toLegacyMask(*suggested.channelMask, stream->output);

        if (suggested.format)
            config->format = toLegacyFormat(*suggested.format);

        return -EINVAL;
    }

    stream->device = device;
    stream->handle = handle;
    stream->mixConfigId = suggested.id;
    stream->aidlFlags = port->flags.value;
    stream->sampleRate = config->sample_rate;
    stream->channelMask = config->channel_mask;
    stream->format = config->format;
    stream->frameSize = audio_bytes_per_frame(stream->output ? audio_channel_count_from_out_mask(config->channel_mask)
                                                             : audio_channel_count_from_in_mask(config->channel_mask),
                                              config->format);

    int32_t deviceConfig = 0;

    if (int status = device->deviceConfig(devices, address, &deviceConfig); status != 0)
        return status;

    int minimumFrames = device->connect(stream, {deviceConfig});
    if (minimumFrames < 0)
        return minimumFrames;

    bool fast = (stream->output ? toLegacyFlags(port->flags.value, true) & AUDIO_OUTPUT_FLAG_FAST
                                : toLegacyFlags(port->flags.value, false) & AUDIO_INPUT_FLAG_FAST) != 0;

    int64_t bufferFrames = std::max<int64_t>(minimumFrames, 1) * (fast ? 2 : 4);
    core::StreamDescriptor desc;

    if (stream->output)
    {
        core::OpenOutputStreamArguments args;
        args.portConfigId = stream->mixConfigId;
        args.bufferSizeFrames = bufferFrames;

        core::OpenOutputStreamReturn result;

        if (int status = toErrno(device->module->openOutputStream(args, &result)); status != 0)
            return status;

        stream->streamOut = result.stream;
        desc = std::move(result.desc);
        toErrno(stream->streamOut->getStreamCommon(&stream->common));
    }
    else
    {
        core::OpenInputStreamArguments args;
        args.portConfigId = stream->mixConfigId;
        args.bufferSizeFrames = bufferFrames;

        core::OpenInputStreamReturn result;

        if (int status = toErrno(device->module->openInputStream(args, &result)); status != 0)
            return status;

        stream->streamIn = result.stream;
        desc = std::move(result.desc);
        toErrno(stream->streamIn->getStreamCommon(&stream->common));
    }

    stream->commands = openQueue<Command>(desc.command);
    stream->replies = openQueue<Reply>(desc.reply);
    stream->data = openQueue<int8_t>(desc.audio.queue);
    if (stream->commands == nullptr || stream->replies == nullptr || stream->data == nullptr)
        return -EIO;

    stream->periodFrames = std::max<int64_t>(desc.bufferSizeFrames / (fast ? 2 : 4), 1);

    std::lock_guard<std::mutex> guard(device->lock);
    device->streams[handle] = stream;

    return 0;
}

void closeStream(Device* device, Stream* stream)
{
    stream->standby();

    if (stream->common != nullptr)
        toErrno(stream->common->close());

    if (stream->patchId != 0)
        toErrno(device->module->resetAudioPatch(stream->patchId));

    if (stream->mixConfigId != 0)
        toErrno(device->module->resetAudioPortConfig(stream->mixConfigId));

    std::lock_guard<std::mutex> guard(device->lock);
    device->streams.erase(stream->handle);
}

int openOutputStream(audio_hw_device* dev, audio_io_handle_t handle, audio_devices_t devices,
                     audio_output_flags_t flags, audio_config* config, audio_stream_out** out, const char* address)
{
    auto* stream = new Stream();
    stream->output = true;

    if (int status = openStream(toDevice(dev), stream, handle, devices, flags, config, address, AUDIO_STREAM_MUSIC);
        status != 0)
    {
        closeStream(toDevice(dev), stream);
        delete stream;

        return status;
    }

    auto& base = stream->base.out;
    fillCommon(&base.common);
    base.get_latency = getLatency;
    base.set_volume = setVolume;
    base.write = write;
    base.get_render_position = getRenderPosition;
    base.get_presentation_position = getPresentationPosition;
    base.update_source_metadata = updateSourceMetadata;
    *out = &base;

    return 0;
}

void closeOutputStream(audio_hw_device* dev, audio_stream_out* out)
{
    Stream* stream = toStream(&out->common);
    closeStream(toDevice(dev), stream);
    delete stream;
}

int openInputStream(audio_hw_device* dev, audio_io_handle_t handle, audio_devices_t devices, audio_config* config,
                    audio_stream_in** in, audio_input_flags_t flags, const char* address, audio_source_t source)
{
    auto* stream = new Stream();
    stream->output = false;

    if (int status = openStream(toDevice(dev), stream, handle, devices, flags, config, address, source); status != 0)
    {
        closeStream(toDevice(dev), stream);
        delete stream;

        return status;
    }

    auto& base = stream->base.in;
    fillCommon(&base.common);
    base.set_gain = setGain;
    base.read = read;
    base.get_input_frames_lost = getInputFramesLost;
    base.get_capture_position = getCapturePosition;
    base.update_sink_metadata = updateSinkMetadata;
    *in = &base;

    return 0;
}

void closeInputStream(audio_hw_device* dev, audio_stream_in* in)
{
    Stream* stream = toStream(&in->common);
    closeStream(toDevice(dev), stream);
    delete stream;
}

int createDevicePatch(Device* device, unsigned int sourceCount, const audio_port_config* sources,
                      unsigned int sinkCount, const audio_port_config* sinks, audio_patch_handle_t* handle)
{
    std::vector<audio::AudioPortConfig> configs;

    if (int status = toErrno(device->module->getAudioPortConfigs(&configs)); status != 0)
        return status;

    core::AudioPatch requested;

    if (*handle != AUDIO_PATCH_HANDLE_NONE)
        requested.id = *handle;

    for (unsigned int i = 0; i < sourceCount + sinkCount; i++)
    {
        const audio_port_config& port = i < sourceCount ? sources[i] : sinks[i - sourceCount];
        if (port.type != AUDIO_PORT_TYPE_DEVICE)
            continue;

        int32_t id = 0;
        const auto* endpoint = device->devicePort(port.ext.device.type, port.ext.device.address);
        if (!endpoint)
            return -EINVAL;

        for (const auto& config : configs)
        {
            if (config.portId != endpoint->id || config.id != endpoint->id)
                continue;

            id = config.id;
            break;
        }

        int status = id ? 0 : device->deviceConfig(port.ext.device.type, port.ext.device.address, &id);
        if (status != 0)
            return status;

        (i < sourceCount ? requested.sourcePortConfigIds : requested.sinkPortConfigIds).push_back(id);
    }

    core::AudioPatch patch;
    int status = toErrno(device->module->setAudioPatch(requested, &patch));
    if (status != 0)
        return status;

    *handle = patch.id;

    return 0;
}

int createAudioPatch(audio_hw_device* dev, unsigned int sourceCount, const audio_port_config* sources,
                     unsigned int sinkCount, const audio_port_config* sinks, audio_patch_handle_t* handle)
{
    Device* device = toDevice(dev);
    bool output = sourceCount == 1 && sources[0].type == AUDIO_PORT_TYPE_MIX;
    const audio_port_config* mix =
        output ? &sources[0] : sinkCount == 1 && sinks[0].type == AUDIO_PORT_TYPE_MIX ? &sinks[0] : nullptr;

    if (mix == nullptr)
        return createDevicePatch(device, sourceCount, sources, sinkCount, sinks, handle);

    Stream* stream = nullptr;
    {
        std::lock_guard<std::mutex> guard(device->lock);
        auto it = device->streams.find(mix->ext.mix.handle);
        if (it == device->streams.end())
            return -EINVAL;

        stream = it->second;
    }

    const audio_port_config* endpoints = output ? sinks : sources;
    unsigned int count = output ? sinkCount : sourceCount;

    std::vector<int32_t> configs;

    for (unsigned int i = 0; i < count; i++)
    {
        int32_t id = 0;

        if (int status = device->deviceConfig(endpoints[i].ext.device.type, endpoints[i].ext.device.address, &id);
            status != 0)
            return status;
        configs.push_back(id);
    }

    if (int status = device->connect(stream, configs); status < 0)
        return status;

    *handle = stream->patchId;

    return 0;
}

int releaseAudioPatch(audio_hw_device* dev, audio_patch_handle_t handle)
{
    Device* device = toDevice(dev);
    std::lock_guard<std::mutex> guard(device->lock);

    for (const auto& entry : device->streams)
    {
        if (entry.second->patchId == handle)
            return 0;
    }

    return toErrno(device->module->resetAudioPatch(handle));
}

int initCheck(const audio_hw_device*)
{
    return 0;
}

int setVoiceVolume(audio_hw_device* dev, float volume)
{
    auto& telephony = toDevice(dev)->telephony;
    if (!telephony)
        return -ENOSYS;

    core::TelecomConfig requested, applied;
    requested.voiceVolume = std::make_unique<core::VoiceVolume>();
    requested.voiceVolume->value = volume;

    return toErrno(telephony->setTelecomConfig(requested, &applied));
}

int setMode(audio_hw_device* dev, audio_mode_t mode)
{
    auto* device = toDevice(dev);
    if (device->telephony)
    {
        int status = toErrno(device->telephony->switchAudioMode(mode));
        if (status != 0)
            return status;
    }

    return toErrno(device->module->updateAudioMode(mode));
}

int setMicMute(audio_hw_device* dev, bool state)
{
    return toErrno(toDevice(dev)->module->setMicMute(state));
}

int getMicMute(const audio_hw_device* dev, bool* state)
{
    return toErrno(toDevice(dev)->module->getMicMute(state));
}

int setParameters(audio_hw_device* dev, const char* pairs)
{
    str_parms* parms = str_parms_create_str(pairs);
    char value[32];

    if (str_parms_get_str(parms, "screen_state", value, sizeof(value)) >= 0)
        toErrno(toDevice(dev)->module->updateScreenState(strcmp(value, "on") == 0));

    int rotation = 0;

    if (str_parms_get_int(parms, "rotation", &rotation) >= 0)
        toErrno(toDevice(dev)->module->updateScreenRotation(rotation / 90));

    str_parms_destroy(parms);

    return 0;
}

char* getParameters(const audio_hw_device*, const char*)
{
    return strdup("");
}

size_t getInputBufferSize(const audio_hw_device*, const audio_config* config)
{
    return config->sample_rate / 50 *
           audio_bytes_per_frame(audio_channel_count_from_in_mask(config->channel_mask), config->format);
}

int setAudioPortConfig(audio_hw_device*, const audio_port_config*)
{
    return 0;
}

int getAudioPort(audio_hw_device*, audio_port*)
{
    return -ENOSYS;
}

int dumpDevice(const audio_hw_device*, int)
{
    return 0;
}

int closeDevice(hw_device_t* device)
{
    delete reinterpret_cast<Device*>(device);

    return 0;
}

int openDevice(const hw_module_t* module, const char* name, hw_device_t** out)
{
    if (strcmp(name, AUDIO_HARDWARE_INTERFACE) != 0)
        return -EINVAL;

    android::ProcessState::self()->startThreadPool();

    auto* device = new Device();
    device->module = android::waitForVintfService<core::IModule>(android::String16("default"));

    if (device->module == nullptr || toErrno(device->module->getAudioPorts(&device->ports)) != 0)
    {
        delete device;

        return -ENODEV;
    }

    if (!device->module->getTelephony(&device->telephony).isOk() || !device->telephony)
        ALOGW("Vendor audio telephony unavailable");

    device->base.common.tag = HARDWARE_DEVICE_TAG;
    device->base.common.version = AUDIO_DEVICE_API_VERSION_3_0;
    device->base.common.module = const_cast<hw_module_t*>(module);
    device->base.common.close = closeDevice;
    device->base.init_check = initCheck;
    device->base.set_voice_volume = setVoiceVolume;
    device->base.set_mode = setMode;
    device->base.set_mic_mute = setMicMute;
    device->base.get_mic_mute = getMicMute;
    device->base.set_parameters = setParameters;
    device->base.get_parameters = getParameters;
    device->base.get_input_buffer_size = getInputBufferSize;
    device->base.open_output_stream = openOutputStream;
    device->base.close_output_stream = closeOutputStream;
    device->base.open_input_stream = openInputStream;
    device->base.close_input_stream = closeInputStream;
    device->base.dump = dumpDevice;
    device->base.create_audio_patch = createAudioPatch;
    device->base.release_audio_patch = releaseAudioPatch;
    device->base.get_audio_port = getAudioPort;
    device->base.set_audio_port_config = setAudioPortConfig;
    *out = &device->base.common;

    return 0;
}

hw_module_methods_t methods = {.open = openDevice};
}

extern "C" __attribute__((visibility("default"))) audio_module HAL_MODULE_INFO_SYM = {
    .common =
        {
            .tag = HARDWARE_MODULE_TAG,
            .module_api_version = AUDIO_MODULE_API_VERSION_0_1,
            .hal_api_version = HARDWARE_HAL_API_VERSION,
            .id = AUDIO_HARDWARE_MODULE_ID,
            .name = "Shiba AIDL audio bridge",
            .author = "LineageOS",
            .methods = &methods,
        },
};
