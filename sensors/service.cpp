#include <android/hardware/sensors/2.0/types.h>
#include <android/hardware/sensors/2.1/ISensors.h>
#include <android/hardware/sensors/BnSensorsCallback.h>
#include <android/hardware/sensors/ISensors.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <fmq/EventFlag.h>
#include <fmq/MessageQueue.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>

#include <atomic>
#include <thread>

namespace
{
using android::sp;
using android::binder::Status;
using android::hardware::EventFlag;
using android::hardware::hidl_vec;
using android::hardware::kSynchronizedReadWrite;
using android::hardware::MessageQueue;
using android::hardware::MQDescriptorSync;
using android::hardware::Return;
using android::hardware::Void;

namespace aidl = android::hardware::sensors;
namespace fmq = android::hardware::common::fmq;
namespace V1_0 = android::hardware::sensors::V1_0;
namespace V2_0 = android::hardware::sensors::V2_0;
namespace V2_1 = android::hardware::sensors::V2_1;
using V1_0::Result;

struct AidlEvent
{
    int64_t timestamp;
    int32_t sensorHandle;
    int32_t sensorType;
    uint8_t tag;
    alignas(8) uint8_t value[72];
};

static_assert(sizeof(AidlEvent) == 96);
static_assert(sizeof(V2_1::Event) == 80);

constexpr uint8_t kAdditionalTag = 9;
constexpr int32_t kUnsupportedFlags = 0x10;
constexpr uint32_t kReadAndProcess = static_cast<uint32_t>(V2_0::EventQueueFlagBits::READ_AND_PROCESS);
constexpr uint32_t kEventsRead = static_cast<uint32_t>(V2_0::EventQueueFlagBits::EVENTS_READ);
constexpr int64_t kWriteTimeoutNs = 5000000000;

using VendorQueue = MessageQueue<AidlEvent, kSynchronizedReadWrite>;
using FrameworkQueue = MessageQueue<V2_1::Event, kSynchronizedReadWrite>;

Result toResult(const Status& status)
{
    if (status.isOk())
        return Result::OK;

    if (status.exceptionCode() == Status::EX_SERVICE_SPECIFIC)
    {
        if (status.serviceSpecificErrorCode() == -22)
            return Result::BAD_VALUE;

        if (status.serviceSpecificErrorCode() == -12)
            return Result::NO_MEMORY;
    }

    if (status.exceptionCode() == Status::EX_ILLEGAL_ARGUMENT)
        return Result::BAD_VALUE;

    if (status.exceptionCode() == Status::EX_SECURITY)
        return Result::PERMISSION_DENIED;

    return Result::INVALID_OPERATION;
}

template <typename T>
T toHidl(const aidl::SensorInfo& in)
{
    T out;
    out.sensorHandle = in.sensorHandle;
    out.name = in.name;
    out.vendor = in.vendor;
    out.version = in.version;
    out.type = static_cast<decltype(out.type)>(in.type);
    out.typeAsString = in.typeAsString;
    out.maxRange = in.maxRange;
    out.resolution = in.resolution;
    out.power = in.power;
    out.minDelay = in.minDelayUs;
    out.fifoReservedEventCount = in.fifoReservedEventCount;
    out.fifoMaxEventCount = in.fifoMaxEventCount;
    out.requiredPermission = in.requiredPermission;
    out.maxDelay = in.maxDelayUs;
    out.flags = in.flags & ~kUnsupportedFlags;

    return out;
}

template <typename T>
hidl_vec<T> toHidl(const std::vector<aidl::SensorInfo>& in)
{
    hidl_vec<T> out(in.size());

    for (size_t i = 0; i < in.size(); i++)
        out[i] = toHidl<T>(in[i]);

    return out;
}

V2_1::Event toHidl(const AidlEvent& in)
{
    V2_1::Event out;
    out.timestamp = in.timestamp;
    out.sensorHandle = in.sensorHandle;
    out.sensorType = static_cast<V2_1::SensorType>(in.sensorType);

    auto* payload = reinterpret_cast<uint8_t*>(&out.u);

    if (in.tag == kAdditionalTag)
    {
        memcpy(payload, in.value, 8);
        memcpy(payload + 8, in.value + 12, sizeof(out.u) - 8);
    }
    else
    {
        memcpy(payload, in.value, sizeof(out.u));
    }

    return out;
}

template <typename T>
fmq::MQDescriptor toAidl(const MQDescriptorSync<T>& desc)
{
    fmq::MQDescriptor out;

    for (const auto& grantor : desc.grantors())
    {
        fmq::GrantorDescriptor converted;
        converted.fdIndex = grantor.fdIndex;
        converted.offset = grantor.offset;
        converted.extent = grantor.extent;
        out.grantors.push_back(converted);
    }

    const native_handle_t* handle = desc.handle();

    for (int i = 0; i < handle->numFds; i++)
        out.handle.fds.emplace_back(android::base::unique_fd(dup(handle->data[i])));

    for (int i = 0; i < handle->numInts; i++)
        out.handle.ints.push_back(handle->data[handle->numFds + i]);

    out.quantum = desc.getQuantum();
    out.flags = desc.getFlags();

    return out;
}

class Callback : public aidl::BnSensorsCallback
{
  public:
    explicit Callback(const sp<V2_1::ISensorsCallback>& callback) : _callback(callback) {}

    Status onDynamicSensorsConnected(const std::vector<aidl::SensorInfo>& sensorInfos) override
    {
        _callback->onDynamicSensorsConnected_2_1(toHidl<V2_1::SensorInfo>(sensorInfos));

        return Status::ok();
    }

    Status onDynamicSensorsDisconnected(const std::vector<int32_t>& sensorHandles) override
    {
        _callback->onDynamicSensorsDisconnected(sensorHandles);

        return Status::ok();
    }

  private:
    sp<V2_1::ISensorsCallback> _callback;
};

class Sensors : public V2_1::ISensors
{
  public:
    explicit Sensors(const sp<aidl::ISensors>& sensors) : _sensors(sensors) {}

    Return<void> getSensorsList(getSensorsList_cb callback) override
    {
        std::vector<aidl::SensorInfo> list;
        _sensors->getSensorsList(&list);
        callback(toHidl<V1_0::SensorInfo>(list));

        return Void();
    }

    Return<void> getSensorsList_2_1(getSensorsList_2_1_cb callback) override
    {
        std::vector<aidl::SensorInfo> list;
        _sensors->getSensorsList(&list);
        callback(toHidl<V2_1::SensorInfo>(list));

        return Void();
    }

    Return<Result> setOperationMode(V1_0::OperationMode mode) override
    {
        return toResult(_sensors->setOperationMode(static_cast<int32_t>(mode)));
    }

    Return<Result> activate(int32_t sensorHandle, bool enabled) override
    {
        return toResult(_sensors->activate(sensorHandle, enabled));
    }

    Return<Result> batch(int32_t sensorHandle, int64_t samplingPeriodNs, int64_t maxReportLatencyNs) override
    {
        return toResult(_sensors->batch(sensorHandle, samplingPeriodNs, maxReportLatencyNs));
    }

    Return<Result> flush(int32_t sensorHandle) override { return toResult(_sensors->flush(sensorHandle)); }

    Return<Result> initialize(const MQDescriptorSync<V1_0::Event>&, const MQDescriptorSync<uint32_t>&,
                              const sp<V2_0::ISensorsCallback>&) override
    {
        return Result::INVALID_OPERATION;
    }

    Return<Result> initialize_2_1(const MQDescriptorSync<V2_1::Event>& eventQueueDescriptor,
                                  const MQDescriptorSync<uint32_t>& wakeLockDescriptor,
                                  const sp<V2_1::ISensorsCallback>& sensorsCallback) override
    {
        stop();
        _frameworkQueue = std::make_unique<FrameworkQueue>(eventQueueDescriptor, true);
        _vendorQueue = std::make_unique<VendorQueue>(_frameworkQueue->getQuantumCount(), true);
        if (!_frameworkQueue->isValid() || !_vendorQueue->isValid())
            return Result::BAD_VALUE;

        if (EventFlag::createEventFlag(_frameworkQueue->getEventFlagWord(), &_frameworkFlag) != android::OK)
            return Result::BAD_VALUE;

        if (EventFlag::createEventFlag(_vendorQueue->getEventFlagWord(), &_vendorFlag) != android::OK)
            return Result::BAD_VALUE;

        _running = true;
        _thread = std::thread(&Sensors::pump, this);

        sp<Callback> callback = new Callback(sensorsCallback);

        return toResult(_sensors->initialize(toAidl(*_vendorQueue->getDesc()), toAidl(wakeLockDescriptor), callback));
    }

    Return<Result> injectSensorData(const V1_0::Event&) override { return Result::INVALID_OPERATION; }

    Return<Result> injectSensorData_2_1(const V2_1::Event&) override { return Result::INVALID_OPERATION; }

    Return<void> registerDirectChannel(const V1_0::SharedMemInfo& mem, registerDirectChannel_cb callback) override
    {
        aidl::SharedMemInfo info;
        info.type = static_cast<int32_t>(mem.type);
        info.format = static_cast<int32_t>(mem.format);
        info.size = static_cast<int32_t>(mem.size);

        const native_handle_t* handle = mem.memoryHandle.getNativeHandle();
        if (handle)
        {
            for (int i = 0; i < handle->numFds; i++)
                info.memoryHandle.fds.emplace_back(android::base::unique_fd(dup(handle->data[i])));

            info.memoryHandle.ints.assign(handle->data + handle->numFds,
                                          handle->data + handle->numFds + handle->numInts);
        }

        int32_t channel = -1;
        Result result = toResult(_sensors->registerDirectChannel(info, &channel));
        callback(result, channel);

        return Void();
    }

    Return<Result> unregisterDirectChannel(int32_t channelHandle) override
    {
        return toResult(_sensors->unregisterDirectChannel(channelHandle));
    }

    Return<void> configDirectReport(int32_t sensorHandle, int32_t channelHandle, V1_0::RateLevel rate,
                                    configDirectReport_cb callback) override
    {
        int32_t token = 0;
        Result result =
            toResult(_sensors->configDirectReport(sensorHandle, channelHandle, static_cast<int32_t>(rate), &token));
        callback(result, token);

        return Void();
    }

  private:
    void stop()
    {
        if (!_thread.joinable())
            return;

        _running = false;
        _vendorFlag->wake(kReadAndProcess);
        _thread.join();
        EventFlag::deleteEventFlag(&_vendorFlag);
        EventFlag::deleteEventFlag(&_frameworkFlag);
    }

    void pump()
    {
        std::vector<AidlEvent> input(_vendorQueue->getQuantumCount());
        std::vector<V2_1::Event> output(input.size());

        while (_running)
        {
            uint32_t state = 0;
            _vendorFlag->wait(kReadAndProcess, &state);

            size_t count = std::min(_vendorQueue->availableToRead(), input.size());

            if (count == 0 || !_vendorQueue->read(input.data(), count))
                continue;

            _vendorFlag->wake(kEventsRead);

            for (size_t i = 0; i < count; i++)
                output[i] = toHidl(input[i]);

            if (!_frameworkQueue->writeBlocking(output.data(), count, kEventsRead, kReadAndProcess, kWriteTimeoutNs,
                                                _frameworkFlag))
                ALOGE("Dropped %zu sensor events", count);
        }
    }

    sp<aidl::ISensors> _sensors;
    std::unique_ptr<FrameworkQueue> _frameworkQueue;
    std::unique_ptr<VendorQueue> _vendorQueue;
    EventFlag* _frameworkFlag = nullptr;
    EventFlag* _vendorFlag = nullptr;
    std::atomic<bool> _running = false;
    std::thread _thread;
};
}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    sp<aidl::ISensors> sensors = android::waitForVintfService<aidl::ISensors>();
    if (sensors == nullptr)
        return 1;

    sp<Sensors> service = new Sensors(sensors);
    if (service->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
