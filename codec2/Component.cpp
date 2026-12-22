#include "Codec2.h"

#include <android-C2Buffer.h>
#include <android/hardware/media/bufferpool2/BnClientManager.h>
#include <android/hardware/media/c2/BnComponentListener.h>
#include <android/hardware/media/c2/BnGraphicBufferAllocator.h>
#include <android/hardware/media/c2/IComponentInterface.h>
#include <C2AllocatorGralloc.h>
#include <C2Buffer.h>
#include <C2Config.h>
#include <C2PlatformSupport.h>
#include <android-base/strings.h>
#include <sync/sync.h>

#include <fcntl.h>
#include <linux/dma-buf.h>
#include <sys/eventfd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <map>
#include <mutex>

namespace shiba
{
namespace
{
using android::binder::Status;
using android::base::unique_fd;
using android::os::ParcelFileDescriptor;

namespace bufferpool2 = android::hardware::media::bufferpool2;

struct DmaHeapAllocation
{
    uint64_t len;
    uint32_t fd;
    uint32_t fdFlags;
    uint64_t heapFlags;
};

constexpr unsigned long kDmaHeapAlloc = _IOWR('H', 0x0, DmaHeapAllocation);

constexpr int32_t kLinearMagic = '\xc2io\x00';
constexpr int32_t kIgbaAllocator = 20;

unique_fd allocateDmabuf(size_t size)
{
    static int heap = open("/dev/dma_heap/system", O_RDONLY | O_CLOEXEC);
    DmaHeapAllocation data = {size, 0, O_RDWR | O_CLOEXEC, 0};

    if (heap < 0 || ioctl(heap, kDmaHeapAlloc, &data) < 0)
        return unique_fd();

    return unique_fd(static_cast<int>(data.fd));
}

aidl::Params toParams(const std::vector<C2Param*>& params)
{
    hidl::Params blob;
    utils::createParamsBlob(&blob, params);

    aidl::Params out;
    out.params = toAidl(blob);

    return out;
}

template <typename T>
std::vector<C2Param*> pointers(const std::vector<T>& params)
{
    std::vector<C2Param*> out;

    for (const auto& param : params)
        out.push_back(const_cast<C2Param*>(static_cast<const C2Param*>(param.get())));

    return out;
}

bool copyLinear(const C2ConstLinearBlock& block, aidl::BaseBlock* base, aidl::Block* out)
{
    C2ReadView view = block.map().get();
    if (view.error() != C2_OK)
        return false;

    size_t size = view.capacity();
    size_t capacity = ((size + 4095) & ~size_t(4095)) + 4096;
    unique_fd fd = allocateDmabuf(capacity);
    if (fd < 0)
        return false;

    void* mapped = mmap(nullptr, size ? size : 1, PROT_WRITE, MAP_SHARED, fd, 0);
    if (mapped == MAP_FAILED)
        return false;

    dma_buf_sync sync = {DMA_BUF_SYNC_START | DMA_BUF_SYNC_WRITE};
    ioctl(fd, DMA_BUF_IOCTL_SYNC, &sync);
    memcpy(mapped, view.data(), size);
    sync.flags = DMA_BUF_SYNC_END | DMA_BUF_SYNC_WRITE;
    ioctl(fd, DMA_BUF_IOCTL_SYNC, &sync);
    munmap(mapped, size ? size : 1);
    base->tag = aidl::BaseBlock::nativeBlock;
    base->native.fds.emplace_back(std::move(fd));
    base->native.ints = {static_cast<int32_t>(capacity & 0xFFFFFFFF), static_cast<int32_t>(uint64_t(capacity) >> 32),
                         kLinearMagic};

    utils::C2Hidl_RangeInfo range;
    range.offset = 0;
    range.length = static_cast<uint32_t>(size);
    out->meta = toParams({&range});

    return true;
}

void passLinear(const C2ConstLinearBlock& block, aidl::BaseBlock* base, aidl::Block* out)
{
    const C2Handle* handle = block.handle();
    base->tag = aidl::BaseBlock::nativeBlock;

    for (int i = 0; i < handle->numFds; i++)
        base->native.fds.emplace_back(unique_fd(dup(handle->data[i])));

    base->native.ints.assign(handle->data + handle->numFds, handle->data + handle->numFds + handle->numInts);

    utils::C2Hidl_RangeInfo range;
    range.offset = block.offset();
    range.length = block.size();
    out->meta = toParams({&range});
}

bool wrapGraphic(const C2ConstGraphicBlock& block, aidl::BaseBlock* base, aidl::Block* out)
{
    uint32_t width, height, format, stride, generation, slot;
    uint64_t usage, bqId;
    android::_UnwrapNativeCodec2GrallocMetadata(block.handle(), &width, &height, &format, &usage, &stride, &generation,
                                                &bqId, &slot);

    native_handle_t* native = android::UnwrapNativeCodec2GrallocHandle(block.handle());
    if (!native)
        return false;

    sp<android::GraphicBuffer> buffer = new android::GraphicBuffer(native, android::GraphicBuffer::CLONE_HANDLE, width,
                                                                   height, format, 1, usage, stride);
    native_handle_delete(native);

    if (buffer->initCheck() != android::OK)
        return false;

    base->tag = aidl::BaseBlock::hwbBlock;
    base->hardware.buffer = buffer;

    utils::C2Hidl_RectInfo rect;
    rect.left = block.crop().left;
    rect.top = block.crop().top;
    rect.width = block.crop().width;
    rect.height = block.crop().height;
    out->meta = toParams({&rect});

    return true;
}

std::shared_ptr<C2Buffer> copyLinearOutput(const aidl::BaseBlock& base, const aidl::Block& block,
                                           const std::shared_ptr<C2BlockPool>& pool)
{
    if (base.native.fds.empty() || !pool)
        return nullptr;

    std::vector<C2Param*> meta;
    hidl_vec<uint8_t> blob = toHidl(block.meta.params);

    if (!utils::parseParamsBlob(&meta, blob) || meta.size() != 1 || !meta[0] ||
        meta[0]->size() != sizeof(utils::C2Hidl_RangeInfo))
        return nullptr;

    auto* range = reinterpret_cast<utils::C2Hidl_RangeInfo*>(meta[0]);
    if (!range->length)
        return nullptr;

    if (!block.fence.fds.empty())
        sync_wait(block.fence.fds[0].get(), -1);

    std::shared_ptr<C2LinearBlock> linear;

    if (pool->fetchLinearBlock(range->length, {C2MemoryUsage::CPU_READ, C2MemoryUsage::CPU_WRITE}, &linear) != C2_OK ||
        !linear)
        return nullptr;

    C2WriteView view = linear->map().get();
    if (view.error() != C2_OK)
        return nullptr;

    int fd = base.native.fds[0].get();
    size_t length = range->length;
    void* mapped = mmap(nullptr, length ? length : 1, PROT_READ, MAP_SHARED, fd, 0);
    if (mapped == MAP_FAILED)
        return nullptr;

    dma_buf_sync sync = {DMA_BUF_SYNC_START | DMA_BUF_SYNC_READ};
    ioctl(fd, DMA_BUF_IOCTL_SYNC, &sync);
    memcpy(view.data(), mapped, range->length);
    sync.flags = DMA_BUF_SYNC_END | DMA_BUF_SYNC_READ;
    ioctl(fd, DMA_BUF_IOCTL_SYNC, &sync);
    munmap(mapped, length ? length : 1);

    return C2Buffer::CreateLinearBuffer(linear->share(0, range->length, C2Fence()));
}

class GraphicAllocator : public aidl::BnGraphicBufferAllocator
{
    std::shared_ptr<C2BlockPool> _pool;
    std::mutex _lock;
    std::map<uint64_t, std::shared_ptr<C2GraphicBlock>> _blocks;
    unique_fd _waitable{eventfd(1, EFD_CLOEXEC)};

  public:
    explicit GraphicAllocator(const std::shared_ptr<C2BlockPool>& pool) : _pool(pool) {}

    Status allocate(const aidl::IGraphicBufferAllocatorDescription& desc,
                    aidl::IGraphicBufferAllocatorAllocation* allocation) override
    {
        std::shared_ptr<C2GraphicBlock> block;
        c2_status_t status = _pool->fetchGraphicBlock(
            desc.width, desc.height, desc.format, android::C2AndroidMemoryUsage::FromGrallocUsage(desc.usage), &block);

        if (status == C2_BLOCKING || status == C2_TIMED_OUT)
            return Status::fromServiceSpecificError(C2_BLOCKING);

        if (status != C2_OK || !block)
            return Status::fromServiceSpecificError(status == C2_OK ? C2_CORRUPTED : status);

        const C2Handle* handle = block->handle();
        uint32_t width, height, format, stride, generation, slot;
        uint64_t usage, bqId;
        android::_UnwrapNativeCodec2GrallocMetadata(handle, &width, &height, &format, &usage, &stride, &generation,
                                                    &bqId, &slot);

        native_handle_t* native = android::UnwrapNativeCodec2GrallocHandle(handle);
        if (!native)
            return Status::fromServiceSpecificError(C2_CORRUPTED);

        sp<android::GraphicBuffer> buffer = new android::GraphicBuffer(native, android::GraphicBuffer::CLONE_HANDLE,
                                                                       width, height, format, 1, usage, stride);
        native_handle_delete(native);

        if (buffer->initCheck() != android::OK)
            return Status::fromServiceSpecificError(C2_CORRUPTED);

        std::lock_guard<std::mutex> guard(_lock);
        _blocks[buffer->getId()] = block;
        allocation->buffer.buffer = buffer;

        return Status::ok();
    }

    Status deallocate(int64_t id, bool* result) override
    {
        std::lock_guard<std::mutex> guard(_lock);
        *result = _blocks.erase(static_cast<uint64_t>(id)) > 0;

        return Status::ok();
    }

    Status getWaitableFd(ParcelFileDescriptor* fd) override
    {
        fd->reset(unique_fd(dup(_waitable)));

        return Status::ok();
    }

    std::shared_ptr<C2GraphicBlock> find(uint64_t id)
    {
        std::lock_guard<std::mutex> guard(_lock);
        auto it = _blocks.find(id);

        return it == _blocks.end() ? nullptr : it->second;
    }

    unique_fd waitableFd() { return unique_fd(dup(_waitable)); }
};

class ClientManager : public bufferpool2::BnClientManager
{
  public:
    Status registerSender(const sp<bufferpool2::IAccessor>&, bufferpool2::IClientManagerRegistration*) override
    {
        return Status::fromServiceSpecificError(1);
    }

    Status registerPassiveSender(const sp<bufferpool2::IAccessor>&, bufferpool2::IClientManagerRegistration*) override
    {
        return Status::fromServiceSpecificError(1);
    }
};

class Component;

class WorkListener : public aidl::BnComponentListener
{
  public:
    std::weak_ptr<Component> owner;

    Status onError(const aidl::Status& status, int32_t errorCode) override;
    Status onFramesRendered(const std::vector<aidl::IComponentListenerRenderedFrame>&) override { return Status::ok(); }
    Status onInputBuffersReleased(const std::vector<aidl::IComponentListenerInputBuffer>& buffers) override;
    Status onTripped(const std::vector<aidl::SettingResult>& results) override;
    Status onWorkDone(const aidl::WorkBundle& bundle) override;
};

class ComponentInterface;

class Component : public C2Component, public std::enable_shared_from_this<Component>
{
    using Listener_t = C2Component::Listener;

    sp<aidl::IComponent> _component;
    sp<WorkListener> _aidlListener;
    std::shared_ptr<ComponentInterface> _intf;
    std::mutex _lock;
    std::shared_ptr<Listener_t> _listener;
    std::map<uint64_t, std::unique_ptr<C2Work>> _pending;
    sp<GraphicAllocator> _allocator;
    std::shared_ptr<C2BlockPool> _linearPool;
    bool _secure;

    std::unique_ptr<C2Work> take(const aidl::WorkOrdinal& ordinal, bool keep)
    {
        std::lock_guard<std::mutex> guard(_lock);
        auto it = _pending.find(static_cast<uint64_t>(ordinal.frameIndex));
        if (it == _pending.end() || keep)
        {
            auto work = std::make_unique<C2Work>();

            if (it != _pending.end())
            {
                work->input.ordinal = it->second->input.ordinal;

                return work;
            }

            work->input.ordinal.timestamp = static_cast<uint64_t>(ordinal.timestampUs);
            work->input.ordinal.frameIndex = static_cast<uint64_t>(ordinal.frameIndex);
            work->input.ordinal.customOrdinal = static_cast<uint64_t>(ordinal.customOrdinal);

            return work;
        }

        std::unique_ptr<C2Work> work = std::move(it->second);
        _pending.erase(it);
        work->input.buffers.clear();

        return work;
    }

    std::shared_ptr<C2Buffer> toC2(const aidl::WorkBundle& bundle, const aidl::Buffer& in)
    {
        if (in.blocks.empty())
            return nullptr;

        const aidl::Block& block = in.blocks[0];

        if (block.index < 0 || static_cast<size_t>(block.index) >= bundle.baseBlocks.size())
            return nullptr;

        const aidl::BaseBlock& base = bundle.baseBlocks[block.index];
        std::shared_ptr<C2Buffer> buffer = base.tag == aidl::BaseBlock::nativeBlock
                                               ? copyLinearOutput(base, block, _linearPool)
                                               : toGraphic(base, block);

        if (!buffer)
            return nullptr;

        std::vector<C2Param*> info;
        hidl_vec<uint8_t> blob = toHidl(in.info.params);

        if (utils::parseParamsBlob(&info, blob))
            for (C2Param* param : info)
            {
                std::unique_ptr<C2Param> copy = param ? C2Param::Copy(*param) : nullptr;
                if (copy)
                    buffer->setInfo(std::shared_ptr<C2Info>(static_cast<C2Info*>(copy.release())));
            }

        return buffer;
    }

    std::shared_ptr<C2Buffer> toGraphic(const aidl::BaseBlock& base, const aidl::Block& block)
    {
        if (base.tag != aidl::BaseBlock::hwbBlock || !base.hardware.buffer || !_allocator)
            return nullptr;

        std::shared_ptr<C2GraphicBlock> graphic = _allocator->find(base.hardware.buffer->getId());
        if (!graphic)
            return nullptr;

        if (!block.fence.fds.empty())
            sync_wait(block.fence.fds[0].get(), -1);

        C2Rect crop(graphic->width(), graphic->height());
        std::vector<C2Param*> meta;
        hidl_vec<uint8_t> blob = toHidl(block.meta.params);

        if (utils::parseParamsBlob(&meta, blob) && meta.size() == 1 && meta[0] &&
            meta[0]->size() == sizeof(utils::C2Hidl_RectInfo))
        {
            auto* rect = reinterpret_cast<utils::C2Hidl_RectInfo*>(meta[0]);
            crop = C2Rect(rect->width, rect->height).at(rect->left, rect->top);
        }

        return C2Buffer::CreateGraphicBuffer(graphic->share(crop, C2Fence()));
    }

    void toC2(const aidl::WorkBundle& bundle, const aidl::FrameData& in, C2FrameData* out)
    {
        out->flags = static_cast<C2FrameData::flags_t>(in.flags);
        out->ordinal.timestamp = static_cast<uint64_t>(in.ordinal.timestampUs);
        out->ordinal.frameIndex = static_cast<uint64_t>(in.ordinal.frameIndex);
        out->ordinal.customOrdinal = static_cast<uint64_t>(in.ordinal.customOrdinal);
        out->buffers.clear();

        for (const auto& buffer : in.buffers)
            if (auto converted = toC2(bundle, buffer))
                out->buffers.push_back(converted);
        out->configUpdate.clear();
        utils::copyParamsFromBlob(&out->configUpdate, toHidl(in.configUpdate.params));
    }

    bool toAidl(const C2Work& work, aidl::WorkBundle* bundle, aidl::Work* out)
    {
        out->input.flags = static_cast<int32_t>(work.input.flags);
        out->input.ordinal.timestampUs = static_cast<int64_t>(work.input.ordinal.timestamp.peeku());
        out->input.ordinal.frameIndex = static_cast<int64_t>(work.input.ordinal.frameIndex.peeku());
        out->input.ordinal.customOrdinal = static_cast<int64_t>(work.input.ordinal.customOrdinal.peeku());

        for (const auto& buffer : work.input.buffers)
        {
            aidl::Buffer converted;

            if (buffer)
            {
                converted.info = toParams(pointers(buffer->info()));

                for (const C2ConstLinearBlock& linear : buffer->data().linearBlocks())
                {
                    aidl::BaseBlock base;
                    aidl::Block block;

                    if (_secure)
                        passLinear(linear, &base, &block);
                    else if (!copyLinear(linear, &base, &block))
                        return false;

                    block.index = static_cast<int32_t>(bundle->baseBlocks.size());
                    bundle->baseBlocks.push_back(std::move(base));
                    converted.blocks.push_back(std::move(block));
                }

                for (const C2ConstGraphicBlock& graphic : buffer->data().graphicBlocks())
                {
                    aidl::BaseBlock base;
                    aidl::Block block;

                    if (!wrapGraphic(graphic, &base, &block))
                        return false;

                    block.index = static_cast<int32_t>(bundle->baseBlocks.size());
                    bundle->baseBlocks.push_back(std::move(base));
                    converted.blocks.push_back(std::move(block));
                }
            }

            out->input.buffers.push_back(std::move(converted));
        }

        out->input.configUpdate = toParams(pointers(work.input.configUpdate));

        for (const auto& worklet : work.worklets)
        {
            aidl::Worklet converted;
            converted.componentId = static_cast<int32_t>(worklet->component);
            converted.tunings = toParams(pointers(worklet->tunings)).params;
            out->worklets.push_back(std::move(converted));
        }

        out->workletsProcessed = 0;
        out->result.status = C2_OK;

        return true;
    }

  public:
    Component(const sp<aidl::IComponent>& component, const sp<WorkListener>& listener,
              const sp<aidl::IConfigurable>& configurable);

    void setOutputPool(C2PortBlockPoolsTuning::output* param);

    void releaseInput(uint64_t frameIndex, size_t arrayIndex)
    {
        std::lock_guard<std::mutex> guard(_lock);
        auto it = _pending.find(frameIndex);
        if (it != _pending.end() && arrayIndex < it->second->input.buffers.size())
            it->second->input.buffers[arrayIndex].reset();
    }

    void onWorkDone(const aidl::WorkBundle& bundle)
    {
        std::list<std::unique_ptr<C2Work>> done;

        for (const auto& in : bundle.works)
        {
            bool incomplete = !in.worklets.empty() && (in.worklets[0].output.flags & C2FrameData::FLAG_INCOMPLETE);
            std::unique_ptr<C2Work> work = take(in.input.ordinal, incomplete);
            work->result = static_cast<c2_status_t>(in.result.status);
            work->workletsProcessed = static_cast<uint32_t>(in.workletsProcessed);

            if (!in.worklets.empty())
            {
                if (work->worklets.empty())
                    work->worklets.emplace_back(new C2Worklet);

                toC2(bundle, in.worklets[0].output, &work->worklets.front()->output);
            }

            done.push_back(std::move(work));
        }

        std::shared_ptr<Listener_t> listener;
        {
            std::lock_guard<std::mutex> guard(_lock);
            listener = _listener;
        }

        if (listener)
            listener->onWorkDone_nb(shared_from_this(), std::move(done));
    }

    void onTripped(const std::vector<aidl::SettingResult>& results)
    {
        std::vector<std::shared_ptr<C2SettingResult>> converted;

        for (const auto& result : results)
        {
            std::unique_ptr<C2SettingResult> c2;

            if (utils::objcpy(&c2, toHidl(result)))
                converted.push_back(std::move(c2));
        }

        std::lock_guard<std::mutex> guard(_lock);

        if (_listener)
            _listener->onTripped_nb(shared_from_this(), converted);
    }

    void onError(int32_t errorCode)
    {
        std::lock_guard<std::mutex> guard(_lock);

        if (_listener)
            _listener->onError_nb(shared_from_this(), static_cast<uint32_t>(errorCode));
    }

    c2_status_t setListener_vb(const std::shared_ptr<Listener_t>& listener, c2_blocking_t) override
    {
        std::lock_guard<std::mutex> guard(_lock);
        _listener = listener;

        return C2_OK;
    }

    c2_status_t queue_nb(std::list<std::unique_ptr<C2Work>>* const items) override
    {
        aidl::WorkBundle bundle;

        for (const auto& work : *items)
        {
            aidl::Work converted;

            if (!toAidl(*work, &bundle, &converted))
                return C2_NO_MEMORY;

            bundle.works.push_back(std::move(converted));
        }

        {
            std::lock_guard<std::mutex> guard(_lock);

            for (auto& work : *items)
            {
                for (auto& buffer : work->input.buffers)
                    if (buffer && buffer->data().type() != C2BufferData::GRAPHIC && !_secure)
                        buffer.reset();
                _pending[work->input.ordinal.frameIndex.peeku()] = std::move(work);
            }
        }

        items->clear();

        return shiba::toC2(_component->queue(bundle));
    }

    c2_status_t announce_nb(const std::vector<C2WorkOutline>&) override { return C2_OMITTED; }

    c2_status_t flush_sm(flush_mode_t, std::list<std::unique_ptr<C2Work>>* const flushedWork) override
    {
        aidl::WorkBundle bundle;
        c2_status_t status = shiba::toC2(_component->flush(&bundle));

        for (const auto& in : bundle.works)
            flushedWork->push_back(take(in.input.ordinal, false));

        return status;
    }

    c2_status_t drain_nb(drain_mode_t mode) override
    {
        return shiba::toC2(_component->drain(mode == DRAIN_COMPONENT_WITH_EOS));
    }

    c2_status_t start() override { return shiba::toC2(_component->start()); }

    c2_status_t stop() override
    {
        c2_status_t status = shiba::toC2(_component->stop());
        std::lock_guard<std::mutex> guard(_lock);
        _pending.clear();

        return status;
    }

    c2_status_t reset() override
    {
        c2_status_t status = shiba::toC2(_component->reset());
        std::lock_guard<std::mutex> guard(_lock);
        _pending.clear();

        return status;
    }

    c2_status_t release() override
    {
        c2_status_t status = shiba::toC2(_component->release());
        std::lock_guard<std::mutex> guard(_lock);
        _pending.clear();
        _allocator.clear();
        _linearPool.reset();

        return status;
    }

    std::shared_ptr<C2ComponentInterface> intf() override;
};

class ComponentInterface : public Interface
{
    std::weak_ptr<Component> _owner;

    template <typename T>
    bool graphic(c2_blocking_t mayBlock) const
    {
        T type(0u);

        return Interface::query_vb({&type}, {}, mayBlock, nullptr) == C2_OK && type.value == C2BufferData::GRAPHIC;
    }

  public:
    explicit ComponentInterface(const sp<aidl::IConfigurable>& base) : Interface(base) {}

    void setOwner(const std::weak_ptr<Component>& owner) { _owner = owner; }

    c2_status_t query_vb(const std::vector<C2Param*>& stackParams, const std::vector<C2Param::Index>& heapIndices,
                         c2_blocking_t mayBlock, std::vector<std::unique_ptr<C2Param>>* const heapParams) const override
    {
        std::vector<C2Param::Index> forwarded;
        std::vector<std::unique_ptr<C2Param>> overrides;

        for (const C2Param::Index& index : heapIndices)
        {
            uint32_t type = static_cast<uint32_t>(index);
            if (type == C2PortAllocatorsTuning::input::PARAM_TYPE &&
                graphic<C2StreamBufferTypeSetting::input>(mayBlock))
            {
                auto allocators = C2PortAllocatorsTuning::input::AllocUnique(1);
                allocators->m.values[0] = android::C2PlatformAllocatorStore::GRALLOC;
                overrides.push_back(std::move(allocators));
            }
            else if (type == C2PortAllocatorsTuning::output::PARAM_TYPE &&
                     graphic<C2StreamBufferTypeSetting::output>(mayBlock))
            {
                auto allocators = C2PortAllocatorsTuning::output::AllocUnique(1);
                allocators->m.values[0] = android::C2PlatformAllocatorStore::GRALLOC;
                overrides.push_back(std::move(allocators));
            }
            else if (type == C2PortSurfaceAllocatorTuning::output::PARAM_TYPE &&
                     graphic<C2StreamBufferTypeSetting::output>(mayBlock))
            {
                overrides.push_back(C2Param::Copy(
                    C2PortSurfaceAllocatorTuning::output(android::C2PlatformAllocatorStore::BUFFERQUEUE)));
            }
            else
            {
                forwarded.push_back(index);
            }
        }

        if (overrides.empty())
            return Interface::query_vb(stackParams, heapIndices, mayBlock, heapParams);

        c2_status_t status = stackParams.empty() && forwarded.empty()
                                 ? C2_OK
                                 : Interface::query_vb(stackParams, forwarded, mayBlock, heapParams);

        if (heapParams)
            for (auto& param : overrides)
                heapParams->push_back(std::move(param));

        return status;
    }

    c2_status_t config_vb(const std::vector<C2Param*>& params, c2_blocking_t mayBlock,
                          std::vector<std::unique_ptr<C2SettingResult>>* const failures) override
    {
        std::vector<std::unique_ptr<C2Param>> copies;
        std::vector<C2Param*> forwarded;

        for (C2Param* param : params)
        {
            if (param && param->index() == C2PortBlockPoolsTuning::output::PARAM_TYPE)
            {
                copies.push_back(C2Param::Copy(*param));

                if (auto owner = _owner.lock())
                    owner->setOutputPool(static_cast<C2PortBlockPoolsTuning::output*>(copies.back().get()));

                forwarded.push_back(copies.back().get());
            }
            else
            {
                forwarded.push_back(param);
            }
        }

        return Interface::config_vb(forwarded, mayBlock, failures);
    }
};

Component::Component(const sp<aidl::IComponent>& component, const sp<WorkListener>& listener,
                     const sp<aidl::IConfigurable>& configurable)
    : _component(component), _aidlListener(listener), _intf(std::make_shared<ComponentInterface>(configurable)),
      _secure(android::base::EndsWith(_intf->getName(), ".secure"))
{}

std::shared_ptr<C2ComponentInterface> Component::intf()
{
    return _intf;
}

void Component::setOutputPool(C2PortBlockPoolsTuning::output* param)
{
    if (param->flexCount() < 1)
        return;

    std::shared_ptr<C2BlockPool> pool;

    if (android::GetCodec2BlockPool(param->m.values[0], shared_from_this(), &pool) != C2_OK || !pool)
        return;

    auto allocatorId = pool->getAllocatorId();
    if (allocatorId != android::C2PlatformAllocatorStore::BUFFERQUEUE &&
        allocatorId != android::C2PlatformAllocatorStore::GRALLOC)
    {
        std::lock_guard<std::mutex> guard(_lock);
        _linearPool = pool;
        param->m.values[0] = C2BlockPool::BASIC_LINEAR;

        return;
    }

    sp<GraphicAllocator> allocator = new GraphicAllocator(pool);
    aidl::IComponentBlockPoolAllocator request;
    request.allocatorId = kIgbaAllocator;
    request.gbAllocator = std::make_unique<aidl::IComponentGbAllocator>();
    request.gbAllocator->waitableFd.reset(allocator->waitableFd());
    request.gbAllocator->igba = allocator;

    aidl::IComponentBlockPool blockPool;

    if (!_component->createBlockPool(request, &blockPool).isOk())
        return;

    {
        std::lock_guard<std::mutex> guard(_lock);
        _allocator = allocator;
    }

    param->m.values[0] = static_cast<C2BlockPool::local_id_t>(blockPool.blockPoolId);
}

Status WorkListener::onError(const aidl::Status&, int32_t errorCode)
{
    if (auto component = owner.lock())
        component->onError(errorCode);

    return Status::ok();
}

Status WorkListener::onInputBuffersReleased(const std::vector<aidl::IComponentListenerInputBuffer>& buffers)
{
    if (auto component = owner.lock())
        for (const auto& buffer : buffers)
            component->releaseInput(static_cast<uint64_t>(buffer.frameIndex), static_cast<size_t>(buffer.arrayIndex));

    return Status::ok();
}

Status WorkListener::onTripped(const std::vector<aidl::SettingResult>& results)
{
    if (auto component = owner.lock())
        component->onTripped(results);

    return Status::ok();
}

Status WorkListener::onWorkDone(const aidl::WorkBundle& bundle)
{
    if (auto component = owner.lock())
        component->onWorkDone(bundle);

    return Status::ok();
}
}

std::shared_ptr<C2Component> createComponent(const sp<aidl::IComponentStore>& store, const std::string& name,
                                             c2_status_t* status)
{
    sp<WorkListener> listener = new WorkListener();
    sp<aidl::IComponent> component;
    *status = toC2(store->createComponent(name, listener, new ClientManager(), &component));
    if (*status != C2_OK || !component)
        return nullptr;

    sp<aidl::IComponentInterface> intf;
    sp<aidl::IConfigurable> configurable;

    if (!component->getInterface(&intf).isOk() || !intf || !intf->getConfigurable(&configurable).isOk() ||
        !configurable)
    {
        *status = C2_CORRUPTED;

        return nullptr;
    }

    auto result = std::make_shared<Component>(component, listener, configurable);
    listener->owner = result;
    std::static_pointer_cast<ComponentInterface>(result->intf())->setOwner(result);

    return result;
}
}
