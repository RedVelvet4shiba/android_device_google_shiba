/*
 * Copyright (C) 2024 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "ApexSupport"

#include <android/dlext.h>
#include <apex_manifest.pb.h>
#include <dlfcn.h>
#include <log/log.h>
#include <unistd.h>

#include <algorithm>
#include <fstream>
#include <string>

extern "C" android_namespace_t* android_get_exported_namespace(const char*);

struct AApexInfo
{
    std::string name;
    int64_t version;
};

namespace
{
    int32_t create(const std::string& apex, AApexInfo** out)
    {
        std::ifstream file("/apex/" + apex + "/apex_manifest.pb", std::ios::binary);
        apex::proto::ApexManifest manifest;
        if (!file || !manifest.ParseFromIstream(&file)) return 3;

        *out = new AApexInfo{manifest.name(), manifest.version()};
        return 0;
    }
}

extern "C" int32_t AApexInfo_create(AApexInfo** out)
{
    char path[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (length < 0) return 2;

    std::string exe(path, length);
    if (exe.rfind("/apex/", 0) != 0) return 1;

    size_t end = exe.find('/', 6);
    if (end == std::string::npos || end == 6) return 1;

    return create(exe.substr(6, end - 6), out);
}

extern "C" int32_t AApexInfo_createWithName(const char* name, AApexInfo** out)
{
    return create(name, out);
}

extern "C" void AApexInfo_destroy(AApexInfo* info)
{
    delete info;
}

extern "C" const char* AApexInfo_getName(const AApexInfo* info)
{
    return info->name.c_str();
}

extern "C" int64_t AApexInfo_getVersion(const AApexInfo* info)
{
    return info->version;
}

extern "C" void* AApexSupport_loadLibrary(const char* name, const char* apexName, int flag)
{
    std::string namespaceName = apexName;
    std::replace(namespaceName.begin(), namespaceName.end(), '.', '_');

    android_namespace_t* ns = android_get_exported_namespace(namespaceName.c_str());
    if (!ns)
    {
        ALOGE("Could not find namespace for %s APEX. Is it visible?", apexName);
        return nullptr;
    }

    const android_dlextinfo info = {.flags = ANDROID_DLEXT_USE_NAMESPACE, .library_namespace = ns};
    void* handle = android_dlopen_ext(name, flag, &info);
    if (!handle) ALOGE("Could not load %s: %s", name, dlerror());

    return handle;
}
