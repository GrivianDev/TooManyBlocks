#ifndef TOOMANYBLOCKS_GRAPHICSINFO_H
#define TOOMANYBLOCKS_GRAPHICSINFO_H

#include <string>

struct GraphicsLimits {
    int maxTextureSize;
    int max3DTextureSize;
    int maxCubeMapTextureSize;

    int maxArrayTextureLayers;

    int maxTextureImageUnits;
    int maxCombinedTextureImageUnits;

    int maxVertexTextureImageUnits;
    int maxVertexAttribs;

    int maxDrawBuffers;
    int maxColorAttachments;

    int maxSamples;

    int maxUniformBufferBindings;
    int maxShaderStorageBufferBindings;

    int maxUniformBlockSize;
    int maxShaderStorageBlockSize;

    int maxVertexUniformComponents;
    int maxFragmentUniformComponents;

    int maxVaryingVectors;

    int maxComputeWorkGroupInvocations;
    int maxComputeWorkGroupCount[3];
    int maxComputeWorkGroupSize[3];

    int maxViewportWidth;
    int maxViewportHeight;

    float maxAnisotropy;
};

struct GraphicsContextInfo {
    int majorVersion;
    int minorVersion;

    bool coreProfile;
    bool compatibilityProfile;

    bool debugContext;
    bool forwardCompatible;
    bool robustAccess;
};

struct GraphicsInfo {
    // Driver / GPU identification
    std::string vendor;
    std::string renderer;
    std::string version;
    std::string shadingLanguageVersion;

    GraphicsContextInfo context;
    GraphicsLimits limits;
};

void queryGraphicsInfo(GraphicsInfo* outInfo);

#endif
