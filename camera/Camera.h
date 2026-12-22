#pragma once

#include <android/hardware/camera/device/3.5/ICameraDevice.h>
#include <android/hardware/camera/device/3.5/ICameraDeviceSession.h>
#include <android/hardware/camera/device/ICameraDevice.h>
#include <system/camera_metadata.h>

namespace shiba
{
using android::sp;
using android::hardware::Return;
using android::hardware::Void;
using android::hardware::hidl_handle;
using android::hardware::hidl_string;
using android::hardware::hidl_vec;
using BinderStatus = android::binder::Status;

namespace camera = android::hardware::camera;
namespace common = camera::common::V1_0;
namespace device = camera::device;
namespace v32 = device::V3_2;
namespace v33 = device::V3_3;
namespace v34 = device::V3_4;
namespace v35 = device::V3_5;
using Status = common::Status;

inline Status toHidl(const BinderStatus& status)
{
    if (status.isOk())
        return Status::OK;

    if (status.exceptionCode() == BinderStatus::EX_SERVICE_SPECIFIC)
    {
        int32_t code = status.serviceSpecificErrorCode();

        return static_cast<Status>(code >= 4 ? code + 1 : code);
    }

    return Status::INTERNAL_ERROR;
}

inline bool filterMetadata(std::vector<uint8_t>& bytes)
{
    if (bytes.empty())
        return true;

    struct Header
    {
        uint32_t size, version, flags, count, capacity, start;
    };

    Header header;
    constexpr size_t entrySize = 16;

    if (bytes.size() < calculate_camera_metadata_size(0, 0))
        return false;

    memcpy(&header, bytes.data(), sizeof(header));

    if (header.size != bytes.size() || header.start < calculate_camera_metadata_size(0, 0) ||
        header.start > bytes.size() || header.count > header.capacity ||
        header.count > (bytes.size() - header.start) / entrySize)
        return false;

    auto* entries = bytes.data() + header.start;
    uint32_t count = 0;

    for (uint32_t i = 0; i < header.count; i++)
    {
        auto* entry = entries + i * entrySize;
        uint32_t tag;
        memcpy(&tag, entry, sizeof(tag));

        if (tag < VENDOR_SECTION_START && get_camera_metadata_tag_type(tag) < 0)
            continue;

        if (i != count)
            memcpy(entries + count * entrySize, entry, entrySize);

        count++;
    }

    memcpy(bytes.data() + offsetof(Header, count), &count, sizeof(count));

    size_t size = bytes.size();

    return validate_camera_metadata_structure(reinterpret_cast<const camera_metadata_t*>(bytes.data()), &size) == 0;
}

inline void dropFormat(std::vector<uint8_t>& bytes, uint32_t tag, int32_t format)
{
    auto* metadata = reinterpret_cast<camera_metadata_t*>(bytes.data());
    camera_metadata_entry_t entry;

    if (bytes.empty() || find_camera_metadata_entry(metadata, tag, &entry) != 0)
        return;

    size_t width = camera_metadata_type_size[entry.type] * 4;
    std::vector<uint8_t> kept;

    for (size_t i = 0; i + 4 <= entry.count; i += 4)
    {
        int64_t value = entry.type == TYPE_INT64 ? entry.data.i64[i] : entry.data.i32[i];
        if (value != format)
            kept.insert(kept.end(), entry.data.u8 + i / 4 * width, entry.data.u8 + (i / 4 + 1) * width);
    }

    if (kept.size() / width * 4 != entry.count)
        update_camera_metadata_entry(metadata, entry.index, kept.data(), kept.size() / width * 4, nullptr);
}

inline void filterFormats(std::vector<uint8_t>& bytes)
{
    constexpr int32_t kP010 = 0x36;
    dropFormat(bytes, ANDROID_SCALER_AVAILABLE_STREAM_CONFIGURATIONS, kP010);
    dropFormat(bytes, ANDROID_SCALER_AVAILABLE_MIN_FRAME_DURATIONS, kP010);
    dropFormat(bytes, ANDROID_SCALER_AVAILABLE_STALL_DURATIONS, kP010);
}

device::StreamConfiguration toAidl(const v34::StreamConfiguration& config, int32_t counter);
Status openSession(const sp<device::ICameraDevice>& device, const sp<v32::ICameraDeviceCallback>& callback,
                   sp<v32::ICameraDeviceSession>* session);
}
