#include "GraphicsInfo.h"

#include <GL/glew.h>

#include <limits>

#include "engine/rendering/GLUtils.h"

void queryGraphicsInfo(GraphicsInfo* outInfo) {
    if (!outInfo) return;

    // Basic identification
    const GLubyte* vendor = nullptr;
    GLCALL(vendor = glGetString(GL_VENDOR));
    if (vendor) {
        outInfo->vendor = reinterpret_cast<const char*>(vendor);
    }

    const GLubyte* renderer = nullptr;
    GLCALL(renderer = glGetString(GL_RENDERER));
    if (renderer) {
        outInfo->renderer = reinterpret_cast<const char*>(renderer);
    }

    const GLubyte* version = nullptr;
    GLCALL(version = glGetString(GL_VERSION));
    if (version) {
        outInfo->version = reinterpret_cast<const char*>(version);
    }

    const GLubyte* shadingLanguageVersion = nullptr;
    GLCALL(shadingLanguageVersion = glGetString(GL_SHADING_LANGUAGE_VERSION));
    if (shadingLanguageVersion) {
        outInfo->shadingLanguageVersion = reinterpret_cast<const char*>(shadingLanguageVersion);
    }

    // OpenGL context
    GLCALL(glGetIntegerv(GL_MAJOR_VERSION, &outInfo->context.majorVersion));
    GLCALL(glGetIntegerv(GL_MINOR_VERSION, &outInfo->context.minorVersion));
    GLint profile = 0;
    GLCALL(glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile));
    outInfo->context.coreProfile = (profile & GL_CONTEXT_CORE_PROFILE_BIT) != 0;
    outInfo->context.compatibilityProfile = (profile & GL_CONTEXT_COMPATIBILITY_PROFILE_BIT) != 0;
    GLint flags = 0;
    GLCALL(glGetIntegerv(GL_CONTEXT_FLAGS, &flags));
    outInfo->context.debugContext = (flags & GL_CONTEXT_FLAG_DEBUG_BIT) != 0;
    outInfo->context.forwardCompatible = (flags & GL_CONTEXT_FLAG_FORWARD_COMPATIBLE_BIT) != 0;

#ifdef GL_CONTEXT_FLAG_ROBUST_ACCESS_BIT
    outInfo->context.robustAccess = (flags & GL_CONTEXT_FLAG_ROBUST_ACCESS_BIT) != 0;
#endif

    // Limits
    GLCALL(glGetIntegerv(GL_MAX_TEXTURE_SIZE, &outInfo->limits.maxTextureSize));
    GLCALL(glGetIntegerv(GL_MAX_3D_TEXTURE_SIZE, &outInfo->limits.max3DTextureSize));
    GLCALL(glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &outInfo->limits.maxCubeMapTextureSize));
    GLCALL(glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &outInfo->limits.maxArrayTextureLayers));
    GLCALL(glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &outInfo->limits.maxTextureImageUnits));
    GLCALL(glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &outInfo->limits.maxCombinedTextureImageUnits));
    GLCALL(glGetIntegerv(GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &outInfo->limits.maxVertexTextureImageUnits));
    GLCALL(glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &outInfo->limits.maxVertexAttribs));
    GLCALL(glGetIntegerv(GL_MAX_DRAW_BUFFERS, &outInfo->limits.maxDrawBuffers));
    GLCALL(glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &outInfo->limits.maxColorAttachments));
    GLCALL(glGetIntegerv(GL_MAX_SAMPLES, &outInfo->limits.maxSamples));

    // Buffer limits
    GLCALL(glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS, &outInfo->limits.maxUniformBufferBindings));
    GLCALL(glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &outInfo->limits.maxUniformBlockSize));

#ifdef GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS
    GLCALL(glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &outInfo->limits.maxShaderStorageBufferBindings));
#endif

#ifdef GL_MAX_SHADER_STORAGE_BLOCK_SIZE
    GLint64 maxSSBOSize = 0;

    GLCALL(glGetInteger64v(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, &maxSSBOSize));

    outInfo->limits.maxShaderStorageBlockSize = static_cast<int>(
        std::min<GLint64>(maxSSBOSize, std::numeric_limits<int>::max())
    );
#endif

    // Shader limits
    GLCALL(glGetIntegerv(GL_MAX_VERTEX_UNIFORM_COMPONENTS, &outInfo->limits.maxVertexUniformComponents));
    GLCALL(glGetIntegerv(GL_MAX_FRAGMENT_UNIFORM_COMPONENTS, &outInfo->limits.maxFragmentUniformComponents));

#ifdef GL_MAX_VARYING_VECTORS
    GLCALL(glGetIntegerv(GL_MAX_VARYING_VECTORS, &outInfo->limits.maxVaryingVectors));
#endif

    // Compute shader limits
#ifdef GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS
    GLCALL(glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &outInfo->limits.maxComputeWorkGroupInvocations));
    GLCALL(glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 0, &outInfo->limits.maxComputeWorkGroupCount[0]));
    GLCALL(glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 1, &outInfo->limits.maxComputeWorkGroupCount[1]));
    GLCALL(glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, 2, &outInfo->limits.maxComputeWorkGroupCount[2]));
    GLCALL(glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 0, &outInfo->limits.maxComputeWorkGroupSize[0]));
    GLCALL(glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 1, &outInfo->limits.maxComputeWorkGroupSize[1]));
    GLCALL(glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, 2, &outInfo->limits.maxComputeWorkGroupSize[2]));
#endif

    // Viewport
    GLint viewport[2] = {};
    GLCALL(glGetIntegerv(GL_MAX_VIEWPORT_DIMS, viewport));
    outInfo->limits.maxViewportWidth = viewport[0];
    outInfo->limits.maxViewportHeight = viewport[1];
}