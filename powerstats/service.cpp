#include "../include/DeathHandler.h"

#include <android/hardware/power/stats/1.0/IPowerStats.h>
#include <android/hardware/power/stats/IPowerStats.h>
#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <hidl/HidlTransportSupport.h>

#include <algorithm>

namespace
{
namespace aidl = android::hardware::power::stats;
namespace V1_0 = android::hardware::power::stats::V1_0;
using android::sp;
using android::hardware::hidl_vec;
using android::hardware::MQDescriptorSync;
using android::hardware::Return;
using android::hardware::Void;

std::vector<int32_t> toAidl(const hidl_vec<uint32_t>& ids)
{
    return std::vector<int32_t>(ids.begin(), ids.end());
}

bool selected(const hidl_vec<uint32_t>& ids, int32_t id)
{
    return ids.size() == 0 || std::find(ids.begin(), ids.end(), static_cast<uint32_t>(id)) != ids.end();
}

class PowerStats : public V1_0::IPowerStats
{
    sp<aidl::IPowerStats> _stats;

  public:
    explicit PowerStats(const sp<aidl::IPowerStats>& stats) : _stats(stats) {}

    Return<void> getRailInfo(getRailInfo_cb cb) override
    {
        std::vector<aidl::Channel> channels;

        if (!_stats->getEnergyMeterInfo(&channels).isOk() || channels.empty())
        {
            cb({}, V1_0::Status::NOT_SUPPORTED);

            return Void();
        }

        hidl_vec<V1_0::RailInfo> rails(channels.size());

        for (size_t i = 0; i < channels.size(); i++)
        {
            rails[i].index = static_cast<uint32_t>(channels[i].id);
            rails[i].railName = android::String8(channels[i].name).c_str();
            rails[i].subsysName = android::String8(channels[i].subsystem).c_str();
            rails[i].samplingRate = 0;
        }

        cb(rails, V1_0::Status::SUCCESS);

        return Void();
    }

    Return<void> getEnergyData(const hidl_vec<uint32_t>& railIndices, getEnergyData_cb cb) override
    {
        std::vector<aidl::EnergyMeasurement> measurements;

        if (!_stats->readEnergyMeter(toAidl(railIndices), &measurements).isOk())
        {
            cb({}, V1_0::Status::FILESYSTEM_ERROR);

            return Void();
        }

        hidl_vec<V1_0::EnergyData> data(measurements.size());

        for (size_t i = 0; i < measurements.size(); i++)
        {
            data[i].index = static_cast<uint32_t>(measurements[i].id);
            data[i].timestamp = static_cast<uint64_t>(measurements[i].timestampMs);
            data[i].energy = static_cast<uint64_t>(measurements[i].energyUWs);
        }

        cb(data, V1_0::Status::SUCCESS);

        return Void();
    }

    Return<void> streamEnergyData(uint32_t, uint32_t, streamEnergyData_cb cb) override
    {
        cb(MQDescriptorSync<V1_0::EnergyData>(), 0, 0, V1_0::Status::NOT_SUPPORTED);

        return Void();
    }

    Return<void> getPowerEntityInfo(getPowerEntityInfo_cb cb) override
    {
        std::vector<aidl::PowerEntity> entities;

        if (!_stats->getPowerEntityInfo(&entities).isOk() || entities.empty())
        {
            cb({}, V1_0::Status::NOT_SUPPORTED);

            return Void();
        }

        hidl_vec<V1_0::PowerEntityInfo> infos(entities.size());

        for (size_t i = 0; i < entities.size(); i++)
        {
            infos[i].powerEntityId = static_cast<uint32_t>(entities[i].id);
            infos[i].powerEntityName = android::String8(entities[i].name).c_str();
            infos[i].type = V1_0::PowerEntityType::SUBSYSTEM;
        }

        cb(infos, V1_0::Status::SUCCESS);

        return Void();
    }

    Return<void> getPowerEntityStateInfo(const hidl_vec<uint32_t>& powerEntityIds,
                                         getPowerEntityStateInfo_cb cb) override
    {
        std::vector<aidl::PowerEntity> entities;

        if (!_stats->getPowerEntityInfo(&entities).isOk())
        {
            cb({}, V1_0::Status::FILESYSTEM_ERROR);

            return Void();
        }

        std::vector<V1_0::PowerEntityStateSpace> spaces;

        for (const auto& entity : entities)
        {
            if (!selected(powerEntityIds, entity.id))
                continue;

            V1_0::PowerEntityStateSpace space;
            space.powerEntityId = static_cast<uint32_t>(entity.id);
            space.states.resize(entity.states.size());

            for (size_t i = 0; i < entity.states.size(); i++)
            {
                space.states[i].powerEntityStateId = static_cast<uint32_t>(entity.states[i].id);
                space.states[i].powerEntityStateName = android::String8(entity.states[i].name).c_str();
            }

            spaces.push_back(std::move(space));
        }

        cb(spaces, V1_0::Status::SUCCESS);

        return Void();
    }

    Return<void> getPowerEntityStateResidencyData(const hidl_vec<uint32_t>& powerEntityIds,
                                                  getPowerEntityStateResidencyData_cb cb) override
    {
        std::vector<aidl::StateResidencyResult> results;

        if (!_stats->getStateResidency(toAidl(powerEntityIds), &results).isOk())
        {
            cb({}, V1_0::Status::FILESYSTEM_ERROR);

            return Void();
        }

        hidl_vec<V1_0::PowerEntityStateResidencyResult> converted(results.size());

        for (size_t i = 0; i < results.size(); i++)
        {
            converted[i].powerEntityId = static_cast<uint32_t>(results[i].id);
            converted[i].stateResidencyData.resize(results[i].stateResidencyData.size());

            for (size_t j = 0; j < results[i].stateResidencyData.size(); j++)
            {
                const auto& in = results[i].stateResidencyData[j];
                auto& out = converted[i].stateResidencyData[j];
                out.powerEntityStateId = static_cast<uint32_t>(in.id);
                out.totalTimeInStateMs = static_cast<uint64_t>(in.totalTimeInStateMs);
                out.totalStateEntryCount = static_cast<uint64_t>(in.totalStateEntryCount);
                out.lastEntryTimestampMs = static_cast<uint64_t>(in.lastEntryTimestampMs);
            }
        }

        cb(converted, V1_0::Status::SUCCESS);

        return Void();
    }
};
}

int main()
{
    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(1, true);

    auto vendor = android::waitForVintfService<aidl::IPowerStats>();
    if (!vendor)
        return 1;

    sp<shiba::DeathHandler> death = new shiba::DeathHandler();

    if (android::IInterface::asBinder(vendor)->linkToDeath(death) != android::OK)
        return 1;

    sp<PowerStats> stats = new PowerStats(vendor);

    if (stats->registerAsService() != android::OK)
        return 1;

    android::hardware::joinRpcThreadpool();

    return 0;
}
