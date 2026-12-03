#pragma once

#include <core/slang-string.h>
#include <slang-rhi.h>

namespace renderer_test
{

// Recognized rhi::Feature names (the `name` spellings from SLANG_RHI_FEATURES), shared by the
// -render-feature option lookup and the profile-to-shader-model mapping.
struct FeatureNameMapEntry
{
    const char* name;
    rhi::Feature feature;
};

extern const FeatureNameMapEntry kFeatureNameMap[];

// Look up a rhi::Feature by its `name` spelling from SLANG_RHI_FEATURES, or Feature::_Count
// when no entry matches.
rhi::Feature getFeatureFromName(const Slang::UnownedStringSlice& featureName);

// Map a target profile name such as "cs_6_0" or "sm_6_9" to the rhi::Feature for its shader
// model, or Feature::_Count when the profile carries no known model. Only the trailing "x_y"
// version of a profile is significant — the same rule the D3D12 backend applies when it parses
// a profile at device creation (getShaderModelFromProfileName in slang-rhi's d3d12-device.cpp
// suffix-matches the version that follows the stage prefix) — so every stage spelling of one
// model (cs_6_0, sm_6_0, ps_6_0…) maps to the same feature, and spellings below the feature
// list (e.g. cs_5_0) map to _Count, which callers treat as "no model check".
rhi::Feature getShaderModelFeatureFromProfileName(const Slang::UnownedStringSlice& profileName);

} // namespace renderer_test
