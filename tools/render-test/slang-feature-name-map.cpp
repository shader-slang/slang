#include "slang-feature-name-map.h"

namespace renderer_test
{

#define SLANG_RHI_FEATURES_X(id, name) {name, rhi::Feature::id},
const FeatureNameMapEntry kFeatureNameMap[] = {SLANG_RHI_FEATURES(SLANG_RHI_FEATURES_X)};
#undef SLANG_RHI_FEATURES_X

rhi::Feature getFeatureFromName(const Slang::UnownedStringSlice& featureName)
{
    for (auto& entry : kFeatureNameMap)
        if (featureName == Slang::UnownedStringSlice(entry.name))
            return entry.feature;

    return rhi::Feature::_Count;
}

rhi::Feature getShaderModelFeatureFromProfileName(const Slang::UnownedStringSlice& profileName)
{
    for (auto& entry : kFeatureNameMap)
    {
        Slang::UnownedStringSlice name(entry.name);
        if (!name.startsWith("sm_"))
            continue;
        // tail(3) is the part starting after the "sm_" prefix (the version), not the trailing
        // characters — matching the backend's own "profileName + 3" parse.
        Slang::UnownedStringSlice version = name.tail(3);
        if (profileName.endsWith(version))
            return entry.feature;
    }
    return rhi::Feature::_Count;
}

} // namespace renderer_test
