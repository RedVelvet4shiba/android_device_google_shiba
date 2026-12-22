#include <dlfcn.h>
#include <string.h>

extern "C" int __system_property_get(const char* name, char* value)
{
    static auto real = reinterpret_cast<int (*)(const char*, char*)>(dlsym(RTLD_NEXT, "__system_property_get"));

    if (strcmp(name, "ro.build.version.sdk") != 0)
        return real(name, value);

    strcpy(value, "34");

    return 2;
}

extern "C" int android_get_device_api_level()
{
    return 34;
}
