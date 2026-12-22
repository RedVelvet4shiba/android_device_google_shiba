#include "Codec2.h"

#include <limits>

namespace shiba
{
namespace
{
hidl::FieldId toHidl(const aidl::FieldId& in)
{
    return {static_cast<uint32_t>(in.offset), static_cast<uint32_t>(in.sizeBytes)};
}

hidl::ParamField toHidl(const aidl::ParamField& in)
{
    return {static_cast<uint32_t>(in.index), toHidl(in.fieldId)};
}

hidl::FieldSupportedValues toHidl(const aidl::FieldSupportedValues& in)
{
    hidl::FieldSupportedValues out;
    hidl_vec<uint64_t> list(in.list.size());

    for (size_t i = 0; i < in.list.size(); i++)
        list[i] = static_cast<uint64_t>(in.list[i]);

    switch (in.tag)
    {
        case aidl::FieldSupportedValues::range:
        {
            const auto& r = in.rangeValue;
            out.range({static_cast<uint64_t>(r.min), static_cast<uint64_t>(r.max), static_cast<uint64_t>(r.step),
                       static_cast<uint64_t>(r.num), static_cast<uint64_t>(r.denom)});
            break;
        }
        case aidl::FieldSupportedValues::values: out.values(list); break;
        case aidl::FieldSupportedValues::flags: out.flags(list); break;
        default: out.empty({}); break;
    }

    return out;
}

hidl::ParamFieldValues toHidl(const aidl::ParamFieldValues& in)
{
    hidl::ParamFieldValues out;
    out.paramOrField = toHidl(in.paramOrField);
    out.values.resize(in.values.size());

    for (size_t i = 0; i < in.values.size(); i++)
        out.values[i] = toHidl(in.values[i]);

    return out;
}
}

hidl::ParamDescriptor toHidl(const aidl::ParamDescriptor& in)
{
    hidl::ParamDescriptor out;
    out.index = static_cast<uint32_t>(in.index);
    out.attrib = static_cast<uint32_t>(in.attrib);
    out.name = in.name;
    out.dependencies.resize(in.dependencies.size());

    for (size_t i = 0; i < in.dependencies.size(); i++)
        out.dependencies[i] = static_cast<uint32_t>(in.dependencies[i]);

    return out;
}

hidl::SettingResult toHidl(const aidl::SettingResult& in)
{
    hidl::SettingResult out;
    out.failure = static_cast<hidl::SettingResult::Failure>(in.failure);
    out.field = toHidl(in.field);
    out.conflicts.resize(in.conflicts.size());

    for (size_t i = 0; i < in.conflicts.size(); i++)
        out.conflicts[i] = toHidl(in.conflicts[i]);

    return out;
}

hidl::StructDescriptor toHidl(const aidl::StructDescriptor& in)
{
    hidl::StructDescriptor out;
    out.type = static_cast<uint32_t>(in.type);
    out.fields.resize(in.fields.size());

    for (size_t i = 0; i < in.fields.size(); i++)
    {
        const auto& f = in.fields[i];
        auto& d = out.fields[i];
        d.fieldId = toHidl(f.fieldId);
        d.type = static_cast<uint32_t>(f.type);
        d.structIndex = static_cast<uint32_t>(f.structIndex);
        d.extent = static_cast<uint32_t>(f.extent);
        d.name = f.name;
        d.namedValues.resize(f.namedValues.size());

        for (size_t j = 0; j < f.namedValues.size(); j++)
            d.namedValues[j] = {f.namedValues[j].name, static_cast<uint64_t>(f.namedValues[j].value)};
    }

    return out;
}

hidl::FieldSupportedValuesQueryResult toHidl(const aidl::FieldSupportedValuesQueryResult& in)
{
    return {static_cast<hidl::Status>(in.status.status), toHidl(in.values)};
}

aidl::FieldSupportedValuesQuery toAidl(const hidl::FieldSupportedValuesQuery& in)
{
    aidl::FieldSupportedValuesQuery out;
    out.field.index = static_cast<int32_t>(in.field.index);
    out.field.fieldId.offset = static_cast<int32_t>(in.field.fieldId.offset);
    out.field.fieldId.sizeBytes = static_cast<int32_t>(in.field.fieldId.size);
    out.type = static_cast<int32_t>(in.type);

    return out;
}

c2_status_t Configurable::query(const std::vector<C2Param*>& stackParams,
                                const std::vector<C2Param::Index>& heapIndices, c2_blocking_t mayBlock,
                                std::vector<std::unique_ptr<C2Param>>* heapParams) const
{
    std::vector<int32_t> indices;

    for (C2Param* param : stackParams)
        if (param)
            indices.push_back(static_cast<int32_t>(param->index()));

    size_t stackCount = indices.size();

    for (const C2Param::Index& index : heapIndices)
        indices.push_back(static_cast<int32_t>(static_cast<uint32_t>(index)));

    aidl::IConfigurableQueryResult result;
    c2_status_t status = toC2(_base->query(indices, mayBlock == C2_MAY_BLOCK, &result));
    if (status != C2_OK)
        return status;

    status = static_cast<c2_status_t>(result.status.status);
    if (status != C2_OK && status != C2_BAD_INDEX)
        return status;

    std::vector<C2Param*> params;
    hidl_vec<uint8_t> blob = toHidl(result.params.params);

    if (!utils::parseParamsBlob(&params, blob))
        return C2_CORRUPTED;

    size_t i = 0;

    for (C2Param* param : params)
    {
        if (stackCount > 0)
        {
            stackCount--;

            if (!param)
                continue;

            while (i < stackParams.size() && !stackParams[i])
                i++;

            if (i >= stackParams.size())
                return C2_CORRUPTED;

            while (i < stackParams.size() && stackParams[i] && stackParams[i]->index() != param->index())
                stackParams[i++]->invalidate();

            if (i < stackParams.size())
                stackParams[i++]->updateFrom(*param);
        }
        else if (param && heapParams)
            heapParams->emplace_back(C2Param::Copy(*param));
    }

    return status;
}

c2_status_t Configurable::config(const std::vector<C2Param*>& params, c2_blocking_t mayBlock,
                                 std::vector<std::unique_ptr<C2SettingResult>>* failures)
{
    hidl::Params blob;

    if (!utils::createParamsBlob(&blob, params))
        return C2_CORRUPTED;

    aidl::Params in;
    in.params = toAidl(blob);

    aidl::IConfigurableConfigResult result;
    c2_status_t status = toC2(_base->config(in, mayBlock == C2_MAY_BLOCK, &result));
    if (status != C2_OK)
        return status;

    for (const auto& failure : result.failures)
    {
        std::unique_ptr<C2SettingResult> converted;

        if (utils::objcpy(&converted, toHidl(failure)) && failures)
            failures->push_back(std::move(converted));
    }

    if (!utils::updateParamsFromBlob(params, toHidl(result.params.params)))
        return C2_CORRUPTED;

    return static_cast<c2_status_t>(result.status.status);
}

c2_status_t Configurable::querySupportedParams(std::vector<std::shared_ptr<C2ParamDescriptor>>* params) const
{
    std::vector<aidl::ParamDescriptor> descriptors;
    c2_status_t status = toC2(_base->querySupportedParams(0, std::numeric_limits<int32_t>::max(), &descriptors));
    if (status != C2_OK)
        return status;

    for (const auto& descriptor : descriptors)
    {
        std::shared_ptr<C2ParamDescriptor> converted;

        if (utils::objcpy(&converted, toHidl(descriptor)))
            params->push_back(converted);
    }

    return C2_OK;
}

c2_status_t Configurable::querySupportedValues(std::vector<C2FieldSupportedValuesQuery>& fields,
                                               c2_blocking_t mayBlock) const
{
    std::vector<hidl::FieldSupportedValuesQuery> hidlFields(fields.size());
    std::vector<aidl::FieldSupportedValuesQuery> aidlFields(fields.size());

    for (size_t i = 0; i < fields.size(); i++)
    {
        if (!utils::objcpy(&hidlFields[i], fields[i]))
            return C2_CORRUPTED;

        aidlFields[i] = toAidl(hidlFields[i]);
    }

    aidl::IConfigurableQuerySupportedValuesResult result;
    c2_status_t status = toC2(_base->querySupportedValues(aidlFields, mayBlock == C2_MAY_BLOCK, &result));
    if (status != C2_OK)
        return status;

    status = static_cast<c2_status_t>(result.status.status);
    if (status != C2_OK)
        return status;

    if (result.values.size() != fields.size())
        return C2_CORRUPTED;

    for (size_t i = 0; i < fields.size(); i++)
        if (!utils::objcpy(&fields[i], hidlFields[i], toHidl(result.values[i])))
            return C2_CORRUPTED;

    return C2_OK;
}

Interface::Interface(const sp<aidl::IConfigurable>& base) : _configurable(base), _id(0)
{
    std::string name;

    if (base->getName(&name).isOk())
        _name = name;

    int32_t id = 0;

    if (base->getId(&id).isOk())
        _id = static_cast<c2_node_id_t>(id);
}
}
