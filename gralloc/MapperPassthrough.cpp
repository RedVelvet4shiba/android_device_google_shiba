#define LOG_TAG "ShibaMapper"

#include <android/hardware/graphics/mapper/4.0/IMapper.h>
#include <log/log.h>
#include <string.h>

using android::hardware::graphics::mapper::V4_0::IMapper;

extern "C" IMapper* createShibaMapper();

extern "C" IMapper* HIDL_FETCH_IMapper(const char* name)
{
    if (!name || strcmp(name, "default") != 0)
        return nullptr;

    IMapper* mapper = createShibaMapper();
    ALOGE_IF(!mapper, "Failed to initialize the Pixel mapper for Gralloc 4");

    return mapper;
}
