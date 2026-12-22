#include <android/hardware/audio/6.0/IDevicesFactory.h>
#include <android/hardware/audio/effect/6.0/IEffectsFactory.h>
#include <android/hardware/bluetooth/audio/2.0/IBluetoothAudioProvidersFactory.h>
#include <hidl/HidlTransportSupport.h>
#include <hidl/LegacySupport.h>
#include <log/log.h>

#include <csignal>

int main()
{
    signal(SIGPIPE, SIG_IGN);
    android::hardware::configureRpcThreadpool(16, true);

    if (android::hardware::registerPassthroughServiceImplementation<
            android::hardware::audio::V6_0::IDevicesFactory>() != android::OK)
        return 1;

    if (android::hardware::registerPassthroughServiceImplementation<
            android::hardware::audio::effect::V6_0::IEffectsFactory>() != android::OK)
        return 1;

    if (android::hardware::registerPassthroughServiceImplementation<
            android::hardware::bluetooth::audio::V2_0::IBluetoothAudioProvidersFactory>() != android::OK)
        ALOGE("Failed to register Bluetooth audio provider");

    android::hardware::joinRpcThreadpool();

    return 0;
}
