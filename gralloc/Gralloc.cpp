#define LOG_TAG "ShibaGralloc"

#include <android/hardware/graphics/allocator/4.0/IAllocator.h>
#include <android/hardware/graphics/allocator/IAllocator.h>
#include <android/hardware/graphics/mapper/4.0/IMapper.h>
#include <binder/IServiceManager.h>
#include <dlfcn.h>
#include <gralloctypes/Gralloc4.h>
#include <log/log.h>
#include <vndksupport/linker.h>

#include "IMapper.h"

namespace android
{
namespace
{
using hardware::hidl_handle;
using hardware::hidl_vec;
using hardware::Return;
using hardware::Void;
using hardware::graphics::mapper::V4_0::Error;
using hardware::graphics::mapper::V4_0::IMapper;
using hardware::graphics::allocator::V4_0::IAllocator;

namespace aidl = hardware::graphics::allocator;

sp<aidl::IAllocator> allocator()
{
    return interface_cast<aidl::IAllocator>(
        defaultServiceManager()->getService(String16("android.hardware.graphics.allocator.IAllocator/default")));
}

aidl::BufferDescriptorInfo convert(const IMapper::BufferDescriptorInfo& info)
{
    aidl::BufferDescriptorInfo result;
    result.name.resize(128);
    memcpy(result.name.data(), info.name.c_str(), std::min<size_t>(info.name.size(), 127));
    result.width = info.width;
    result.height = info.height;
    result.layerCount = info.layerCount;
    result.format = static_cast<int32_t>(info.format);
    result.usage = info.usage;
    result.reservedSize = info.reservedSize;

    return result;
}

class Allocator : public IAllocator
{
  public:
    Return<void> allocate(const hidl_vec<uint8_t>& descriptor, uint32_t count, allocate_cb cb) override
    {
        IMapper::BufferDescriptorInfo info;

        if (gralloc4::decodeBufferDescriptorInfo(descriptor, &info) != OK || count > INT32_MAX)
        {
            cb(Error::BAD_DESCRIPTOR, 0, {});

            return Void();
        }

        auto service = allocator();
        aidl::AllocationResult result;

        if (!service || !service->allocate2(convert(info), count, &result).isOk() || result.buffers.size() != count)
        {
            ALOGE("allocate2 failed for %ux%u format %d", info.width, info.height, int(info.format));
            cb(Error::NO_RESOURCES, 0, {});

            return Void();
        }

        hidl_vec<hidl_handle> handles(count);

        for (size_t i = 0; i < count; ++i)
        {
            auto& buffer = result.buffers[i];
            auto handle = native_handle_create(buffer.fds.size(), buffer.ints.size());
            if (!handle)
            {
                cb(Error::NO_RESOURCES, 0, {});

                return Void();
            }

            handles[i].setTo(handle, true);

            for (size_t j = 0; j < buffer.fds.size(); ++j)
                handle->data[j] = buffer.fds[j].release().release();

            std::copy(buffer.ints.begin(), buffer.ints.end(), handle->data + handle->numFds);
        }

        cb(Error::NONE, result.stride, handles);

        return Void();
    }
};

class Mapper : public IMapper
{
  public:
    explicit Mapper(const AIMapperV5& mapper) : mMapper(mapper) {}

    Return<void> createDescriptor(const BufferDescriptorInfo& info, createDescriptor_cb cb) override
    {
        hidl_vec<uint8_t> descriptor;
        auto status = gralloc4::encodeBufferDescriptorInfo(info, &descriptor);
        cb(status == OK ? Error::NONE : Error::BAD_DESCRIPTOR, descriptor);

        return Void();
    }

    Return<void> importBuffer(const hidl_handle& raw, importBuffer_cb cb) override
    {
        buffer_handle_t handle = nullptr;
        auto error = mMapper.importBuffer(raw.getNativeHandle(), &handle);
        cb(Error(error), const_cast<native_handle_t*>(handle));

        return Void();
    }

    Return<Error> freeBuffer(void* buffer) override { return Error(mMapper.freeBuffer(handle(buffer))); }

    Return<Error> validateBufferSize(void* buffer, const BufferDescriptorInfo& info, uint32_t stride) override
    {
        using namespace gralloc4;

        if (!matches(buffer, MetadataType_Width, decodeWidth, info.width) ||
            !matches(buffer, MetadataType_Height, decodeHeight, info.height) ||
            !matches(buffer, MetadataType_LayerCount, decodeLayerCount, info.layerCount) ||
            !matches(buffer, MetadataType_PixelFormatRequested, decodePixelFormatRequested, info.format))
            return Error::BAD_VALUE;

        MetadataType strideType{MetadataType_Width.name, 23};
        hidl_vec<uint8_t> bytes;

        if (read(buffer, strideType, &bytes) != Error::NONE || bytes.size() < sizeof(stride))
            return Error::BAD_VALUE;

        uint32_t actual;
        memcpy(&actual, bytes.data() + bytes.size() - sizeof(actual), sizeof(actual));

        return actual == stride ? Error::NONE : Error::BAD_VALUE;
    }

    Return<void> getTransportSize(void* buffer, getTransportSize_cb cb) override
    {
        uint32_t fds = 0, ints = 0;
        auto error = mMapper.getTransportSize(handle(buffer), &fds, &ints);
        cb(Error(error), fds, ints);

        return Void();
    }

    Return<void> lock(void* buffer, uint64_t usage, const Rect& rect, const hidl_handle& fence, lock_cb cb) override
    {
        int fd = -1;

        if (fence.getNativeHandle() && fence->numFds == 1)
        {
            fd = dup(fence->data[0]);
            if (fd < 0)
            {
                cb(Error::NO_RESOURCES, nullptr);

                return Void();
            }
        }

        void* data = nullptr;
        ARect region{rect.left, rect.top, rect.left + rect.width, rect.top + rect.height};
        auto error = mMapper.lock(handle(buffer), usage, region, fd, &data);
        cb(Error(error), data);

        return Void();
    }

    Return<void> unlock(void* buffer, unlock_cb cb) override
    {
        int fd = -1;
        auto error = mMapper.unlock(handle(buffer), &fd);
        hidl_handle fence;

        if (fd >= 0)
        {
            auto h = native_handle_create(1, 0);
            if (!h)
            {
                close(fd);
                cb(Error::NO_RESOURCES, {});

                return Void();
            }

            h->data[0] = fd;
            fence.setTo(h, true);
        }

        cb(Error(error), fence);

        return Void();
    }

    Return<void> flushLockedBuffer(void* buffer, flushLockedBuffer_cb cb) override
    {
        cb(Error(mMapper.flushLockedBuffer(handle(buffer))), {});

        return Void();
    }

    Return<Error> rereadLockedBuffer(void* buffer) override
    {
        return Error(mMapper.rereadLockedBuffer(handle(buffer)));
    }

    Return<void> isSupported(const BufferDescriptorInfo& info, isSupported_cb cb) override
    {
        auto service = allocator();
        bool supported = false;
        bool ok = service && service->isSupported(convert(info), &supported).isOk();
        cb(ok ? Error::NONE : Error::NO_RESOURCES, supported);

        return Void();
    }

    Return<void> get(void* buffer, const MetadataType& type, get_cb cb) override
    {
        hidl_vec<uint8_t> bytes;
        auto error = read(buffer, type, &bytes);
        cb(error, bytes);

        return Void();
    }

    Return<Error> set(void* buffer, const MetadataType& type, const hidl_vec<uint8_t>& bytes) override
    {
        return Error(mMapper.setMetadata(handle(buffer), {type.name.c_str(), type.value}, bytes.data(), bytes.size()));
    }

    Return<void> getFromBufferDescriptorInfo(const BufferDescriptorInfo&, const MetadataType&,
                                             getFromBufferDescriptorInfo_cb cb) override
    {
        cb(Error::UNSUPPORTED, {});

        return Void();
    }

    Return<void> listSupportedMetadataTypes(listSupportedMetadataTypes_cb cb) override
    {
        cb(Error::UNSUPPORTED, {});

        return Void();
    }

    Return<void> dumpBuffer(void*, dumpBuffer_cb cb) override
    {
        cb(Error::UNSUPPORTED, {});

        return Void();
    }

    Return<void> dumpBuffers(dumpBuffers_cb cb) override
    {
        cb(Error::UNSUPPORTED, {});

        return Void();
    }

    Return<void> getReservedRegion(void* buffer, getReservedRegion_cb cb) override
    {
        void* region = nullptr;
        uint64_t size = 0;
        auto error = mMapper.getReservedRegion(handle(buffer), &region, &size);
        cb(Error(error), region, size);

        return Void();
    }

  private:
    static buffer_handle_t handle(void* buffer) { return static_cast<buffer_handle_t>(buffer); }

    Error read(void* buffer, const MetadataType& type, hidl_vec<uint8_t>* bytes) const
    {
        AIMapper_MetadataType key{type.name.c_str(), type.value};
        int32_t size = mMapper.getMetadata(handle(buffer), key, nullptr, 0);
        if (size < 0)
            return Error(-size);

        bytes->resize(size);

        if (!size)
            return Error::NONE;

        auto result = mMapper.getMetadata(handle(buffer), key, bytes->data(), size);

        return result == size ? Error::NONE : Error::BAD_VALUE;
    }

    template <typename T, typename U>
    bool matches(void* buffer, const MetadataType& type, status_t (*decode)(const hidl_vec<uint8_t>&, T*),
                 U expected) const
    {
        hidl_vec<uint8_t> bytes;
        T value;

        return read(buffer, type, &bytes) == Error::NONE && decode(bytes, &value) == OK && value == expected;
    }

    const AIMapperV5& mMapper;
};
} // namespace

extern "C" IMapper* createShibaMapper()
{
    void* so = android_load_sphal_library("mapper.pixel.so", RTLD_NOW | RTLD_LOCAL);
    if (!so)
    {
        ALOGE("Cannot load mapper.pixel.so: %s", dlerror());

        return nullptr;
    }

    auto load = reinterpret_cast<decltype(&AIMapper_loadIMapper)>(dlsym(so, "AIMapper_loadIMapper"));
    AIMapper* mapper = nullptr;

    if (!load || load(&mapper) != AIMAPPER_ERROR_NONE || !mapper || mapper->version < AIMAPPER_VERSION_5)
    {
        dlclose(so);

        return nullptr;
    }

    ALOGI("Loaded Pixel mapper version %u", mapper->version);

    return new Mapper(mapper->v5);
}

extern "C" IAllocator* createShibaAllocator()
{
    return new Allocator();
}
} // namespace android
