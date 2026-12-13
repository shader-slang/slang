#!/usr/bin/python3

import os
import sys
from pathlib import Path

# Directory for generated files relative to slang top
genTargetDirectory = "tests/generated/capabilities/texture/types/"

# Table of test input types with the appropriate Slang texture types
#
# Tests specifications for all these types must be specified by
# backends. See getMetalTests() for a simple example.
#
# A WTexture input uses the format RGBA32Float and one mip level. WebGPU needs the format of the
# shader and a single mip level for a storage texture.
testInputForTestType = {
    "Texture1D<float4>"        : "Texture1D(size=4, content = one)",
    "Texture1DArray<float4>"   : "Texture1D(size=4, content = one, arrayLength=2)",
    "Texture2D<float4>"        : "Texture2D(size=4, content = one)",
    "Texture2DArray<float4>"   : "Texture2D(size=4, content = one, arrayLength=2)",
    "Texture2DMS<float4>"      : "Texture2D(size=4, content = one, sampleCount = four)",
    "Texture2DMSArray<float4>" : "Texture2D(size=4, content = one, sampleCount = four, arrayLength=2)",
    "Texture3D<float4>"        : "Texture3D(size=4, content = one)",
    "TextureCube<float4>"      : "TextureCube(size=4, content = one)",
    "TextureCubeArray<float4>" : "TextureCube(size=4, content = one, arrayLength=2)",

    "DepthTexture1D"        : "Texture1D(format=D32Float, size=4, content = one)",
    "DepthTexture1DArray"   : "Texture1D(format=D32Float, size=4, content = one, arrayLength=2)",
    "DepthTexture2D"        : "Texture2D(format=D32Float, size=4, content = one)",
    "DepthTexture2DArray"   : "Texture2D(format=D32Float, size=4, content = one, arrayLength=2)",
    "DepthTexture2DMS"      : "Texture2D(format=D32Float, size=4, content = one, sampleCount = four)",
    "DepthTexture2DMSArray" : "Texture2D(format=D32Float, size=4, content = one, sampleCount = four, arrayLength=2)",
    "DepthTexture3D"        : "Texture3D(format=D32Float, size=4, content = one)",
    "DepthTextureCube"      : "TextureCube(format=D32Float, size=4, content = one)",
    "DepthTextureCubeArray" : "TextureCube(format=D32Float, size=4, content = one, arrayLength=2)",

    "RWTexture1D<float4>"        : "RWTexture1D(mipMaps=1, size=4, content = one)",
    "RWTexture1DArray<float4>"   : "RWTexture1D(mipMaps=1, size=4, content = one, arrayLength=2)",
    "RWTexture2D<float4>"        : "RWTexture2D(mipMaps=1, size=4, content = one)",
    "RWTexture2DArray<float4>"   : "RWTexture2D(mipMaps=1, size=4, content = one, arrayLength=2)",
    "RWTexture2DMS<float4>"      : "RWTexture2D(mipMaps=1, size=4, content = one, sampleCount = four)",
    "RWTexture2DMSArray<float4>" : "RWTexture2D(mipMaps=1, size=4, content = one, sampleCount = four, arrayLength=2)",
    "RWTexture3D<float4>"        : "RWTexture3D(mipMaps=1, size=4, content = one)",

    "WTexture1D<float4>"        : "RWTexture1D(format=RGBA32Float, mipMaps=1, size=4, content = one)",
    "WTexture1DArray<float4>"   : "RWTexture1D(format=RGBA32Float, mipMaps=1, size=4, content = one, arrayLength=2)",
    "WTexture2D<float4>"        : "RWTexture2D(format=RGBA32Float, mipMaps=1, size=4, content = one)",
    "WTexture2DArray<float4>"   : "RWTexture2D(format=RGBA32Float, mipMaps=1, size=4, content = one, arrayLength=2)",
    "WTexture3D<float4>"        : "RWTexture3D(format=RGBA32Float, mipMaps=1, size=4, content = one)",

    "FeedbackTexture2D<SAMPLER_FEEDBACK_MIN_MIP>"      : "Texture2D(size=4, content = one)",
    "FeedbackTexture2DArray<SAMPLER_FEEDBACK_MIN_MIP>" : "Texture2D(size=4, content = one, arrayLength=2)",

    "RasterizerOrderedTexture1D<float4>"        : "RWTexture1D(mipMaps=1, size=4, content = one)",
    "RasterizerOrderedTexture1DArray<float4>"   : "RWTexture1D(mipMaps=1, size=4, content = one, arrayLength=2)",
    "RasterizerOrderedTexture2D<float4>"        : "RWTexture2D(mipMaps=1, size=4, content = one)",
    "RasterizerOrderedTexture2DArray<float4>"   : "RWTexture2D(mipMaps=1, size=4, content = one, arrayLength=2)",
    "RasterizerOrderedTexture3D<float4>"        : "RWTexture3D(mipMaps=1, size=4, content = one)",
}


# TEST OP
#
# sampler ops, level 0
#   1  - sample with 1-dimensional coord
#   2  - sample with 2-dimensional coord
#   3  - sample with 3-dimensional coord
#   4  - sample with 4-dimensional coord
#
# load ops without sampler state
#  11  - load with 1-dimensional coord
#  12  - load with 2-dimensional coord
#  13  - load with 3-dimensional coord
#  14  - load with 4-dimensional coord
#  15  - load with 2-dimensional coord + sample index
#  16  - load with 3-dimensional coord + sample index
#
# store ops
#  21  - store with 1-dimensional coord
#  22  - store with 2-dimensional coord
#  23  - store with 3-dimensional coord
#
# feedback sampler ops, level 0
#  32  - write sampler feedback with 2-dimensional coord
#  33  - write sampler feedback with 3-dimensional coord
#
# depth/shadow sampler ops, level 0
#  41  - sample with 1-dimensional coord
#  42  - sample with 2-dimensional coord
#  43  - sample with 3-dimensional coord
#  44  - sample with 4-dimensional coord
#
# Function getStatementsForTestOp() returns the respective code to access a texture with the specified op.

# Returns the URL of an issue. A number is an issue of the Slang repository. A string such as
# "slang-rhi#1028" is an issue of another repository of the shader-slang organization.
def getIssueUrl(issue):
    if isinstance(issue, str):
        repo, number = issue.split("#")
        return f"https://github.com/shader-slang/{repo}/issues/{number}"
    return f"https://github.com/shader-slang/slang/issues/{issue}"

# Test info for Target/Texture type combo
class TestInfo:

    # Constructor
    #
    # minVersion: Minimum backend version required for the test type. Version 'None'
    #             signifies that the texture type is not supported at all on the target.
    #
    # testOp:     Test operation code (see the list above)
    def __init__(self, minVersion, testOp):
        self.minVersion = minVersion
        self.testOp = testOp
        self.disableForIssue = None
        self.disableComputeForIssue = None
        self.disableNegativeTestForIssue = None
        self.requiredExtension = None
        self.negativeWithoutExtension = False
        self.requiredRenderFeature = None

    # Add an extension to the profile of the positive and negative tests. Use it
    # when the type needs a GLSL extension that no GLSL version includes. The
    # negative test has the extension too, so only the GLSL version can make it fail.
    def requireExtension(self, extension):
        self.requiredExtension = extension
        return self

    # Make the negative test use the version of the positive test, without the extension
    # that requireExtension() adds. Use it when the extension, and not the GLSL version,
    # is what the type needs. Call it after requireExtension().
    def negativeTestWithoutExtension(self):
        self.negativeWithoutExtension = True
        return self

    # Pass '-render-feature <name>' to the compute test, for example "texture-formats-tier2".
    # Use it when the type works only on a device that has the feature. The test is skipped
    # on a device without the feature.
    def renderFeature(self, name):
        self.requiredRenderFeature = name
        return self

    # Mark the test completely skipped due to a bug
    def bug(self, issue):
        self.disableForIssue = issue
        return self

    # Mark the functional compute test skipped due to a bug
    def disableComputeTest(self, issue):
        self.disableComputeForIssue = issue
        return self

    # Mark the negative test skipped due to a bug
    def disableNegativeTest(self, issue):
        self.disableNegativeTestForIssue = issue
        return self

# Test specifications for the WGSL backend
def getWgslTests():

    backend = {
        "name" : "wgsl",
        "versions" : [
            ("1.0", "wgsl", "wgpu")
        ]
    }

    tests = {
        "Texture1D<float4>"        : TestInfo("1.0", 12),
        "Texture1DArray<float4>"   : TestInfo(None,  13),
        "Texture2D<float4>"        : TestInfo("1.0", 13),
        "Texture2DArray<float4>"   : TestInfo("1.0", 14),
        "Texture2DMS<float4>"      : TestInfo("1.0", 13),
        "Texture2DMSArray<float4>" : TestInfo(None,  14),
        "Texture3D<float4>"        : TestInfo("1.0", 14),
        "TextureCube<float4>"      : TestInfo("1.0", 3),
        "TextureCubeArray<float4>" : TestInfo("1.0", 4),

        "DepthTexture1D"           : TestInfo(None,  41),
        "DepthTexture1DArray"      : TestInfo(None,  42),
        "DepthTexture2D"           : TestInfo("1.0", 42).disableComputeTest("slang-rhi#1029"),
        "DepthTexture2DArray"      : TestInfo("1.0", 43).disableComputeTest("slang-rhi#1029"),
        "DepthTexture2DMS"         : TestInfo("1.0", 15).disableComputeTest("slang-rhi#1029"),
        "DepthTexture2DMSArray"    : TestInfo(None,  16),
        "DepthTexture3D"           : TestInfo(None,  43),
        "DepthTextureCube"         : TestInfo("1.0", 43).disableComputeTest("slang-rhi#1029"),
        "DepthTextureCubeArray"    : TestInfo("1.0", 44).disableComputeTest("slang-rhi#1029"),

        "RWTexture1D<float4>"        : TestInfo("1.0", 11).renderFeature("texture-formats-tier2").disableComputeTest("slang-rhi#1028"),
        "RWTexture1DArray<float4>"   : TestInfo(None,  12),
        "RWTexture2D<float4>"        : TestInfo("1.0", 12).renderFeature("texture-formats-tier2").disableComputeTest("slang-rhi#1028"),
        "RWTexture2DArray<float4>"   : TestInfo("1.0", 13).renderFeature("texture-formats-tier2").disableComputeTest("slang-rhi#1028"),
        "RWTexture2DMS<float4>"      : TestInfo(None,  15),
        "RWTexture2DMSArray<float4>" : TestInfo(None,  16),
        "RWTexture3D<float4>"        : TestInfo("1.0", 13).renderFeature("texture-formats-tier2").disableComputeTest("slang-rhi#1028"),

        "WTexture1D<float4>"        : TestInfo("1.0", 21),
        "WTexture1DArray<float4>"   : TestInfo(None,  22),
        "WTexture2D<float4>"        : TestInfo("1.0", 22),
        "WTexture2DArray<float4>"   : TestInfo("1.0", 23),
        "WTexture3D<float4>"        : TestInfo("1.0", 23),

        "FeedbackTexture2D<SAMPLER_FEEDBACK_MIN_MIP>"      : TestInfo(None,  32),
        "FeedbackTexture2DArray<SAMPLER_FEEDBACK_MIN_MIP>" : TestInfo(None,  33),

        "RasterizerOrderedTexture1D<float4>"        : TestInfo(None,  21),
        "RasterizerOrderedTexture1DArray<float4>"   : TestInfo(None,  22),
        "RasterizerOrderedTexture2D<float4>"        : TestInfo(None,  22),
        "RasterizerOrderedTexture2DArray<float4>"   : TestInfo(None,  23),
        "RasterizerOrderedTexture3D<float4>"        : TestInfo(None,  23),
    }

    return (backend, tests)

# Test specifications for Metal
def getMetalTests():

    backend = {
        "name" : "metal",
        "versions" : [
            ("1.0", None, None), # unsupported by Slang
            ("2.0", None, None), # unsupported by Slang
            ("2.3", "metal -profile metallib_2_3", "metal"),
            ("2.4", "metal -profile metallib_2_4", "metal"),
        ]
    }

    tests = {
        "Texture1D<float4>"        : TestInfo("1.0", 12),
        "Texture1DArray<float4>"   : TestInfo("1.0", 13),
        "Texture2D<float4>"        : TestInfo("1.0", 13),
        "Texture2DArray<float4>"   : TestInfo("1.0", 14),
        "Texture2DMS<float4>"      : TestInfo("1.0", 15).disableComputeTest(14974),
        "Texture2DMSArray<float4>" : TestInfo("2.0", 16).disableComputeTest(14974),
        "Texture3D<float4>"        : TestInfo("1.0", 14),
        "TextureCube<float4>"      : TestInfo("1.0", 3),
        "TextureCubeArray<float4>" : TestInfo("1.0", 4),

        "DepthTexture1D"           : TestInfo(None,  41),
        "DepthTexture1DArray"      : TestInfo(None,  42),
        "DepthTexture2D"           : TestInfo("1.0", 42),
        "DepthTexture2DArray"      : TestInfo("1.0", 43),
        "DepthTexture2DMS"         : TestInfo("1.0", 15).disableComputeTest(14974),
        "DepthTexture2DMSArray"    : TestInfo("2.0", 16).disableComputeTest(14974),
        "DepthTexture3D"           : TestInfo(None,  43),
        "DepthTextureCube"         : TestInfo("1.0", 43),
        "DepthTextureCubeArray"    : TestInfo("1.0", 44),

        "RWTexture1D<float4>"        : TestInfo("1.0", 11),
        "RWTexture1DArray<float4>"   : TestInfo("1.0", 12),
        "RWTexture2D<float4>"        : TestInfo("1.0", 12),
        "RWTexture2DArray<float4>"   : TestInfo("1.0", 13),
        "RWTexture2DMS<float4>"      : TestInfo(None,  15),
        "RWTexture2DMSArray<float4>" : TestInfo(None,  16),
        "RWTexture3D<float4>"        : TestInfo("1.0", 13),

        "WTexture1D<float4>"        : TestInfo("1.0", 21),
        "WTexture1DArray<float4>"   : TestInfo("1.0", 22),
        "WTexture2D<float4>"        : TestInfo("1.0", 22),
        "WTexture2DArray<float4>"   : TestInfo("1.0", 23),
        "WTexture3D<float4>"        : TestInfo("1.0", 23),

        "FeedbackTexture2D<SAMPLER_FEEDBACK_MIN_MIP>"      : TestInfo(None,  32),
        "FeedbackTexture2DArray<SAMPLER_FEEDBACK_MIN_MIP>" : TestInfo(None,  33),

        "RasterizerOrderedTexture1D<float4>"        : TestInfo("2.0", 21),
        "RasterizerOrderedTexture1DArray<float4>"   : TestInfo("2.0", 22),
        "RasterizerOrderedTexture2D<float4>"        : TestInfo("2.0", 22),
        "RasterizerOrderedTexture2DArray<float4>"   : TestInfo("2.0", 23),
        "RasterizerOrderedTexture3D<float4>"        : TestInfo("2.0", 23),
    }

    return (backend, tests)


def getGlslTests(nameSuffix, simpleTarget, computeTestTarget):

    backend = {
        "name" : f"glsl{nameSuffix}",
        "positive-label" : "main",
        "versions" : [
            ("110", None, None), # unsupported by Slang
            ("120", None, None), # unsupported by Slang
            ("130", None, None), # unsupported by Slang
            ("140", None, None), # unsupported by Slang
            ("150", f"{simpleTarget} -profile glsl_150", computeTestTarget),
            ("330", f"{simpleTarget} -profile glsl_330", computeTestTarget),
            ("400", f"{simpleTarget} -profile glsl_400", computeTestTarget),
            ("410", f"{simpleTarget} -profile glsl_410", computeTestTarget),
            ("420", f"{simpleTarget} -profile glsl_420", computeTestTarget),
            ("430", f"{simpleTarget} -profile glsl_430", computeTestTarget),
            ("440", f"{simpleTarget} -profile glsl_440", computeTestTarget),
            ("450", f"{simpleTarget} -profile glsl_450", computeTestTarget),
            ("460", f"{simpleTarget} -profile glsl_460", computeTestTarget),
        ]
    }

    tests = {
        "Texture1D<float4>"        : TestInfo("110", 1),
        "Texture1DArray<float4>"   : TestInfo("130", 2),
        "Texture2D<float4>"        : TestInfo("110", 2),
        "Texture2DArray<float4>"   : TestInfo("130", 3),
        "Texture2DMS<float4>"      : TestInfo("150", 13), # bare Load supported since GLSL 1.50 (#11874)
        "Texture2DMSArray<float4>" : TestInfo("150", 14), # bare Load supported since GLSL 1.50 (#11874)
        "Texture3D<float4>"        : TestInfo("110", 3),
        "TextureCube<float4>"      : TestInfo("110", 3),
        "TextureCubeArray<float4>" : TestInfo("400", 4),

        "DepthTexture1D"           : TestInfo("110", 41),
        "DepthTexture1DArray"      : TestInfo("130", 42),
        "DepthTexture2D"           : TestInfo("110", 42),
        "DepthTexture2DArray"      : TestInfo("130", 43).requireExtension("GL_EXT_texture_shadow_lod"),
        "DepthTexture2DMS"         : TestInfo("150", 15), # bare Load supported since GLSL 1.50 (#11874)
        "DepthTexture2DMSArray"    : TestInfo("150", 16), # bare Load supported since GLSL 1.50 (#11874)
        "DepthTexture3D"           : TestInfo(None,  43),
        "DepthTextureCube"         : TestInfo("130", 43).requireExtension("GL_EXT_texture_shadow_lod"),
        "DepthTextureCubeArray"    : TestInfo("400", 44).requireExtension("GL_EXT_texture_shadow_lod"),

        "RWTexture1D<float4>"        : TestInfo("420", 11),
        "RWTexture1DArray<float4>"   : TestInfo("420", 12),
        "RWTexture2D<float4>"        : TestInfo("420", 12),
        "RWTexture2DArray<float4>"   : TestInfo("420", 13),
        "RWTexture2DMS<float4>"      : TestInfo("420", 15),
        "RWTexture2DMSArray<float4>" : TestInfo("420", 16),
        "RWTexture3D<float4>"        : TestInfo("420", 13),

        "WTexture1D<float4>"        : TestInfo("420", 21),
        "WTexture1DArray<float4>"   : TestInfo("420", 22),
        "WTexture2D<float4>"        : TestInfo("420", 22),
        "WTexture2DArray<float4>"   : TestInfo("420", 23),
        "WTexture3D<float4>"        : TestInfo("420", 23),

        "FeedbackTexture2D<SAMPLER_FEEDBACK_MIN_MIP>"      : TestInfo(None,  32),
        "FeedbackTexture2DArray<SAMPLER_FEEDBACK_MIN_MIP>" : TestInfo(None,  33),

        "RasterizerOrderedTexture1D<float4>"        : TestInfo("450", 21).requireExtension("GL_ARB_fragment_shader_interlock").negativeTestWithoutExtension(),
        "RasterizerOrderedTexture1DArray<float4>"   : TestInfo("450", 22).requireExtension("GL_ARB_fragment_shader_interlock").negativeTestWithoutExtension(),
        "RasterizerOrderedTexture2D<float4>"        : TestInfo("450", 22).requireExtension("GL_ARB_fragment_shader_interlock").negativeTestWithoutExtension(),
        "RasterizerOrderedTexture2DArray<float4>"   : TestInfo("450", 23).requireExtension("GL_ARB_fragment_shader_interlock").negativeTestWithoutExtension(),
        "RasterizerOrderedTexture3D<float4>"        : TestInfo("450", 23).requireExtension("GL_ARB_fragment_shader_interlock").negativeTestWithoutExtension(),
    }

    return (backend, tests)


# Determines the backend versions for the positive and the negative tests:
#
# Positive test uses the lowest version that supports the texture type.
#
# Negative test uses the highest version that does not supports the texture type.
def getPositiveNegativeBackendTargets(backend, minSupportedVersion):

    negativeTestTarget = None
    minimumVersionMet = False

    for versionTuple in backend["versions"]:
        if versionTuple[0] == minSupportedVersion:
            minimumVersionMet = True

        # is this version unsupported by Slang
        if versionTuple[1] is None:
            continue

        # supported, so update negative or positive test target accordingly
        if minimumVersionMet:
            return (versionTuple, negativeTestTarget)
        else:
            negativeTestTarget = versionTuple

    # if we get here, we didn't find a working target version for the positive test
    if (minSupportedVersion is None) or minimumVersionMet:
        return (None, negativeTestTarget)

    # a test refers to undefined target version, bail out
    print(f"Undefined version: {minSupportedVersion}")
    sys.exit(1)


# Returns a statement or statements to exercise the texture type. The return type is a string,
# every statement in their own line.
def getStatementsForTestOp(testOp):

    opToStatements = {
        1 : "ret = int((texHandle.SampleLevel(samplerState, float(0), float(0))).x);",
        2 : "ret = int((texHandle.SampleLevel(samplerState, float2(0, 0), float(0))).x);",
        3 : "ret = int((texHandle.SampleLevel(samplerState, float3(0, 0, 0), float(0))).x);",
        4 : "ret = int((texHandle.SampleLevel(samplerState, float4(0, 0, 0, 0), float(0))).x);",
        11 : "ret = int((texHandle.Load(int(0))).x);",
        12 : "ret = int((texHandle.Load(int2(0, 0))).x);",
        13 : "ret = int((texHandle.Load(int3(0, 0, 0))).x);",
        14 : "ret = int((texHandle.Load(int4(0, 0, 0, 0))).x);",
        15 : "ret = int((texHandle.Load(int2(0, 0), 0)).x);",
        16 : "ret = int((texHandle.Load(int3(0, 0, 0), 0)).x);",
        21 : [ "texHandle.Store(int(0), float4(0, 0, 0, 0));", "ret = 1;" ],
        22 : [ "texHandle.Store(int2(0, 0), float4(0, 0, 0, 0));", "ret = 1;"],
        23 : [ "texHandle.Store(int3(0, 0, 0), float4(0, 0, 0, 0));", "ret = 1;"],
        32 : [ "texHandle.WriteSamplerFeedbackLevel(feedbackSamplerInput2D, samplerState, float2(0, 0), float(0));", "ret = 0;"],
        33 : [ "texHandle.WriteSamplerFeedbackLevel(feedbackSamplerInput2DArray, samplerState, float3(0, 0, 0), float(0));", "ret = 0;"],
        41 : "ret = int((texHandle.SampleCmpLevelZero(samplerComparisonState, float(0), float(0))).x);",
        42 : "ret = int((texHandle.SampleCmpLevelZero(samplerComparisonState, float2(0, 0), float(0))).x);",
        43 : "ret = int((texHandle.SampleCmpLevelZero(samplerComparisonState, float3(0, 0, 0), float(0))).x);",
        44 : "ret = int((texHandle.SampleCmpLevelZero(samplerComparisonState, float4(0, 0, 0, 0), float(0))).x);",
    }

    statements = opToStatements[testOp]

    if isinstance(statements, str):
        return statements
    elif isinstance(statements, list):
        return "\n    ".join(statements)
    else:
        print(f"Undefined test spec type for op code: {testOp}")
        sys.exit(1)


def generateSingleTest(filepath, backend, testType, testInfo):

    global testInputForTestType

    # Determine the first supporting version and highest non-supporting version
    (positiveTestTarget, negativeTestTarget) = \
        getPositiveNegativeBackendTargets(backend, testInfo.minVersion)

    positiveTestTargetVersion = None
    if positiveTestTarget is not None:
        positiveTestTargetVersion = positiveTestTarget[0]

    negativeTestTargetVersion = None
    if negativeTestTarget is not None:
        negativeTestTargetVersion = negativeTestTarget[0]

    # The negative test of a type that needs an extension uses the version of the positive
    # test and no extension.
    if testInfo.negativeWithoutExtension:
        assert testInfo.requiredExtension is not None and positiveTestTarget is not None
        negativeTestTarget = positiveTestTarget
        negativeTestTargetVersion = positiveTestTargetVersion

    # Determine test targets
    positiveSimpleTestTarget = "None"
    positiveComputeTestTarget = "None"
    negativeSimpleTestTarget = "None"
    disablePositiveSimpleTestPrefix = ""
    disableComputeTestPrefix = ""
    disableFragmentTestPrefix = ""
    disableNegativeSimpleTestPrefix = ""

    if positiveTestTarget is not None:
        positiveSimpleTestTarget = positiveTestTarget[1]
        if testInfo.requiredExtension is not None:
            positiveSimpleTestTarget += f"+{testInfo.requiredExtension}"
        positiveComputeTestTarget = positiveTestTarget[2]
    else:
        disablePositiveSimpleTestPrefix = "DISABLE_"
        disableComputeTestPrefix = "DISABLE_"
        disableFragmentTestPrefix = "DISABLE_"

    if negativeTestTarget is not None:
        negativeSimpleTestTarget = negativeTestTarget[1]
        if testInfo.requiredExtension is not None and not testInfo.negativeWithoutExtension:
            negativeSimpleTestTarget += f"+{testInfo.requiredExtension}"
    else:
        disableNegativeSimpleTestPrefix = "DISABLE_"

    additionalTestInput = ""
    # ops 0..9 and 30..39 require sampler state
    if (testInfo.testOp in range(0, 9)) or (testInfo.testOp in range(30, 39)):
        additionalTestInput += '''
//TEST_INPUT: Sampler(filteringMode=point):name samplerState
SamplerState samplerState;
'''

    # ops 40..49 require sampler comparison state (shadow/depth sampling)
    if testInfo.testOp in range(40, 49):
        additionalTestInput += '''
//TEST_INPUT: Sampler(depthCompare):name samplerComparisonState
SamplerComparisonState samplerComparisonState;
'''

    # ops 32 and 33 require also input texture for feedback sampling
    if testInfo.testOp == 32:
        additionalTestInput += '''
Texture2D<float4> feedbackSamplerInput2D;
'''

    if testInfo.testOp == 33:
        additionalTestInput += '''
Texture2DArray<float4> feedbackSamplerInput2DArray;
'''

    computeTestOptions = ""
    if testInfo.requiredRenderFeature is not None:
        computeTestOptions = f" -render-feature {testInfo.requiredRenderFeature}"

    # The runtime test of the fragment shader draws one triangle with three vertices. The vertex
    # shader outputs fixed positions, so that the triangle covers the whole viewport.
    # `render-test` looks for the entry points `vertexMain` and `fragmentMain`. It also sets the
    # global buffer `Uniforms` of every graphics test, and it fails when the shader has no such
    # buffer. So the shader declares the buffer, although the vertex shader does not use it.
    vertexEntrySource = """cbuffer Uniforms
{
    float4x4 modelViewProjection;
}

[shader("vertex")]
float4 vertexMain(uint vertexID : SV_VertexID) : SV_Position
{
    float2 positions[3] = { float2(-1, -1), float2(3, -1), float2(-1, 3) };
    return float4(positions[vertexID], 0.5, 1);
}
"""

    labelName = "fragmentMain"
    if "positive-label" in backend:
        labelName = backend["positive-label"]

    # determine if tests are disabled
    testDisabledComment = ""

    if testInfo.disableForIssue is not None:
        # test completely disabled
        disablePositiveSimpleTestPrefix = "DISABLE_"
        disableNegativeSimpleTestPrefix = "DISABLE_"
        disableComputeTestPrefix = "DISABLE_"
        disableFragmentTestPrefix = "DISABLE_"
        testDisabledComment = f"\n// Test disabled, see {getIssueUrl(testInfo.disableForIssue)}"
    else:
        if testInfo.disableComputeForIssue is not None:
            # the compute and the fragment runtime test instances disabled
            disableComputeTestPrefix = "DISABLE_"
            disableFragmentTestPrefix = "DISABLE_"
            testDisabledComment += f"\n// Runtime tests disabled, see {getIssueUrl(testInfo.disableComputeForIssue)}"

        if disableNegativeSimpleTestPrefix == "" and testInfo.disableNegativeTestForIssue is not None:
            # the negative test instance disabled
            disableNegativeSimpleTestPrefix = "DISABLE_"
            testDisabledComment += f"\n// Negative test disabled, see {getIssueUrl(testInfo.disableNegativeTestForIssue)}"

    # A rasterizer-ordered texture is valid only in a fragment shader. For example, Metal rejects
    # the attribute raster_order_group in a kernel function. The compute test is not generated for
    # these types, and the fragment runtime test covers them.
    if testType.startswith("RasterizerOrdered"):
        disableComputeTestPrefix = "DISABLE_"
        if testInfo.disableForIssue is None:
            testDisabledComment += "\n// Compute test disabled, because the type is valid only in the fragment stage"

    # The compute test line runs once for the target that `targets=` names. A test that has no
    # target is always disabled, and its line has `targets=none`.
    computeTestTargets = "none" if positiveComputeTestTarget == "None" else positiveComputeTestTarget

    testStr = f"""// THIS IS A GENERATED FILE. DO NOT EDIT!
// Instead, edit extras/test-generators/generate-tests-capabilities-texture-types.py, and
// regenerate this test by running:
//
//     extras/test-generators/generate-tests-capabilities-texture-types.py
//
// Texture types capability test: {backend['name']} / {testType}
// - Type supported since target version:  {testInfo.minVersion}
// - Target version for positive test:     {positiveTestTargetVersion}
// - Target version for negative test:     {negativeTestTargetVersion}
//
{testDisabledComment}
//{disablePositiveSimpleTestPrefix}TEST:SIMPLE(filecheck=POSITIVE): -restrictive-capability-check -entry fragmentMain -stage fragment -target {positiveSimpleTestTarget}
//{disableComputeTestPrefix}TEST:COMPARE_COMPUTE(targets={computeTestTargets}, filecheck-buffer=POSITIVE_RESULT):{computeTestOptions}
//{disableFragmentTestPrefix}TEST:COMPARE_RENDER_COMPUTE(targets={computeTestTargets}, filecheck-buffer=POSITIVE_RESULT):{computeTestOptions}
//{disableNegativeSimpleTestPrefix}TEST:SIMPLE(diag=NEGATIVE,non-exhaustive): -restrictive-capability-check -entry fragmentMain -stage fragment -target {negativeSimpleTestTarget}

//TEST_INPUT: ubuffer(data=[0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

//TEST_INPUT: {testInputForTestType[testType]}:name texHandle
{testType} texHandle;
{additionalTestInput}
{vertexEntrySource}
[shader(\"fragment\")]
float4 fragmentMain(float4 position : SV_Position) : SV_Target
{{
// POSITIVE-NOT: {{{{(error|warning).*}}}}:
// POSITIVE-LABEL: {labelName}
// POSITIVE-NOT: {{{{(error|warning).*}}}}:

//NEGATIVE: error

    // The triangle covers the whole viewport. Only the fragment of the pixel (0, 0) does the
    // work, so that no two fragments write to the same element of the output buffer.
    if (uint(position.x) != 0)
        discard;
    if (uint(position.y) != 0)
        discard;

    int ret = 0;
    {getStatementsForTestOp(testInfo.testOp)}
    outputBuffer[0] = 0x12345 + ret;
    return float4(0, 0, 0, 1);
}}

[numthreads(4, 1, 1)]
void computeMain()
{{
    int ret = 0;
    {getStatementsForTestOp(testInfo.testOp)}
    outputBuffer[0] = 0x12345 + ret;
}}
// POSITIVE_RESULT: 12346
"""

    # write the generated test to file
    with open(filepath, "w") as f:
        f.write(testStr)


def generateTests(backendTestTuple):
    backend = backendTestTuple[0]
    tests = backendTestTuple[1]

    print(f"Generating tests for backend {backend['name']}")

    for testType, testInfo in tests.items():
        filepath = f"gen-types-{backend['name']}-{testType.split('<')[0].lower()}.slang"
        print(f"- {filepath}")

        generateSingleTest(filepath, backend, testType, testInfo)


def main():
    if len(sys.argv) != 1:
        print("Generates texture types capabilities tests for all backends")
        print("")
        print("The pattern for generated tests is: gen-types-<backend>-<texture-type>.slang")
        sys.exit(1)

    # switch to target directory
    global genTargetDirectory

    slangTopDirectory = os.path.abspath(os.path.join(os.path.dirname(__file__), "../.."))
    genTestDirectory = os.path.join(slangTopDirectory, genTargetDirectory)

    Path(genTestDirectory).mkdir(parents=True, exist_ok=True)
    os.chdir(genTestDirectory)

    generateTests(getWgslTests())
    generateTests(getMetalTests())
    generateTests(getGlslTests(nameSuffix='-vk', simpleTarget='glsl', computeTestTarget='glsl'))


if __name__ == "__main__":
    main()

