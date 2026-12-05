#include "Renderer.h"

#include <GL/glew.h>

#include <chrono>
#include <glm/glm.hpp>

#include "Application.h"
#include "Logger.h"
#include "engine/rendering/GLUtils.h"
#include "engine/rendering/camera/Camera.h"
#include "engine/rendering/passes/FXAARenderpass.h"
#include "engine/rendering/passes/FinalOutputpass.h"
#include "engine/rendering/passes/OpaqueRenderpass.h"
#include "engine/rendering/passes/ResolverRenderpass.h"
#include "engine/rendering/passes/SSAORenderpass.h"
#include "engine/rendering/passes/ShadowRenderpass.h"
#include "engine/rendering/passes/TransformFeebackpass.h"
#include "engine/rendering/passes/TransparencyRenderpass.h"
#include "engine/scene/renderables/SkeletalMesh.h"
#include "game/GameInstance.h"

static constexpr float fullScreenQuadCCW[] = {
    // Position   // UV-Coords
    -1.0f, 1.0f,  0.0f, 1.0f,  // Top-Left
    -1.0f, -1.0f, 0.0f, 0.0f,  // Bottom-Left
    1.0f,  -1.0f, 1.0f, 0.0f,  // Bottom-Right

    -1.0f, 1.0f,  0.0f, 1.0f,  // Top-Left
    1.0f,  -1.0f, 1.0f, 0.0f,  // Bottom-Right
    1.0f,  1.0f,  1.0f, 1.0f   // Top-Right
};

static constexpr float fullScreenQuadCW[] = {
    // Position   // UV-Coords
    1.0f,  -1.0f, 1.0f, 0.0f,  // Bottom-Right
    -1.0f, -1.0f, 0.0f, 0.0f,  // Bottom-Left
    -1.0f, 1.0f,  0.0f, 1.0f,  // Top-Links

    1.0f,  -1.0f, 1.0f, 0.0f,  // Bottom-Right
    -1.0f, 1.0f,  0.0f, 1.0f,  // Top-Left
    1.0f,  1.0f,  1.0f, 1.0f   // Top-Right
};

void Renderer::updateRenderContext(const ApplicationContext& context) {
    if (m_currentRenderContext.scene) {
        m_currentRenderContext.scene->query(
            m_currentRenderContext.viewport.frustum.getBounds(), [this](Renderable* object) {
                if (object->isVisible() && object->isReady() &&
                    isObjectInView(object, m_currentRenderContext.viewport.frustum)) {
                    m_renderResources.spatialCameraViewObjects.push_back(object);
                }
            }
        );
    }

    glm::uvec2 newScreenRes = glm::uvec2(context.state.screenWidth, context.state.screenHeight);
    m_currentRenderContext.screenResChanged = newScreenRes != m_currentRenderContext.currScreenRes;
    m_currentRenderContext.currScreenRes = newScreenRes;
    m_currentRenderContext.deltaTime = context.instance->gameState.deltaTime;
    m_currentRenderContext.elapsedTime = context.instance->gameState.elapsedGameTime;

    m_currentRenderContext.ssao.enabled = getPass<SSAORenderpass>()->isEnabled();
    m_currentRenderContext.fxaa.enabled = getPass<FXAARenderpass>()->isEnabled();

    // Update camera aspect ratio just in case it changed via resize of screen.
    context.instance->m_player->getCamera()->setAspectRatio(
        static_cast<float>(context.state.screenWidth) / static_cast<float>(context.state.screenHeight)
    );
}

void Renderer::init() {
    if (glewInit() != GLEW_OK) {
        throw std::runtime_error("Error initializing glew!");
    }

    // GLEnableDebugging();

    queryGraphicsInfo(&m_graphicsInfo);

    GLCALL(glEnable(GL_DEPTH_TEST));
    GLCALL(glEnable(GL_CULL_FACE));  // Enable face culling
    GLCALL(glCullFace(GL_BACK));     // Specify that back faces should be culled (not rendered)
    GLCALL(glFrontFace(GL_CW));      // Specify frontfaces as faces with clockwise winding
    GLCALL(glClearColor(0.0f, 0.0f, 0.0f, 1.0f));

    m_shaderManager.setup();

    auto transformFeebackpass = std::make_unique<TransformFeedbackpass>(&m_shaderManager, &m_binder);
    auto shadowpass = std::make_unique<ShadowRenderpass>(&m_shaderManager, &m_binder);
    auto ssaoRenderpass = std::make_unique<SSAORenderpass>(&m_shaderManager, &m_binder);
    auto opaqueRenderpass = std::make_unique<OpaqueRenderpass>(&m_shaderManager, &m_binder);
    auto transparencyRenderpass = std::make_unique<TransparencyRenderpass>(&m_shaderManager, &m_binder);
    auto resolverRenderpass = std::make_unique<ResolverRenderpass>(&m_shaderManager, &m_binder);
    auto fxaaRenderpass = std::make_unique<FXAARenderpass>(&m_shaderManager, &m_binder);
    auto outputPass = std::make_unique<FinalOutputpass>(&m_shaderManager, &m_binder);

    LightProcessor& lightProcessor = shadowpass->getLightProcessor();
    m_renderResources.priodLightsBuffer.reserve(lightProcessor.getTotalSupportedLights());
    m_currentRenderContext.lighting.shadowMapAtlases = lightProcessor.getShadowMapAtlases();
    m_currentRenderContext.lighting.lightBuff = lightProcessor.getLightUniformBuffer();
    m_currentRenderContext.lighting.shadowMapBuff = lightProcessor.getShadowMapUniformBuffer();

    m_renderpasses.push_back(std::move(transformFeebackpass));
    m_renderpasses.push_back(std::move(shadowpass));
    m_renderpasses.push_back(std::move(ssaoRenderpass));
    m_renderpasses.push_back(std::move(opaqueRenderpass));
    m_renderpasses.push_back(std::move(transparencyRenderpass));
    m_renderpasses.push_back(std::move(resolverRenderpass));
    m_renderpasses.push_back(std::move(fxaaRenderpass));
    m_renderpasses.push_back(std::move(outputPass));

    // Create vertex array / buffer for fullscreen quad
    m_fullScreenQuad_vbo = VertexBuffer::create(fullScreenQuadCW, sizeof(fullScreenQuadCW));
    VertexBufferLayout layout;
    layout.push(GL_FLOAT, 2);  // Position
    layout.push(GL_FLOAT, 2);  // Screen UV
    m_fullScreenQuad_vbo.setLayout(layout);
    m_fullScreenQuad_vao = VertexArray::create();
    m_fullScreenQuad_vao.addBuffer(m_fullScreenQuad_vbo);

    FrameBuffer::bindDefault();
}

void Renderer::setViewport(const Camera* viewport) {
    m_currentRenderContext.viewport.view = viewport->getViewMatrix();
    m_currentRenderContext.viewport.projection = viewport->getProjectionMatrix();
    m_currentRenderContext.viewport.viewProjection = viewport->getViewProjMatrix();
    m_currentRenderContext.viewport.frustum = Frustum(m_currentRenderContext.viewport.viewProjection);
    m_currentRenderContext.viewport.transform = viewport->getGlobalTransform();
}

void Renderer::setScene(SpatialQueriable<Renderable*>* scene) { m_currentRenderContext.scene = scene; }

void Renderer::submitLight(Light* light) {
    if (!light) return;
    m_renderResources.lights.push_back(light);
}

void Renderer::submitRenderable(Renderable* obj) {
    if (obj && obj->isVisible() && obj->isReady() && isObjectInView(obj, m_currentRenderContext.viewport.frustum)) {
        m_renderResources.submittedObjects.push_back(obj);
    }
}

void Renderer::render(const ApplicationContext& context) {
    updateRenderContext(context);

    auto start = std::chrono::high_resolution_clock::now();
    for (const std::unique_ptr<Renderpass>& pass : m_renderpasses) {
        if (!pass->isEnabled()) continue;
        pass->run(m_currentRenderContext, m_renderResources, context);
    }
    auto end = std::chrono::high_resolution_clock::now();

    m_lastRenderTimeMs = std::chrono::duration<float, std::milli>(end - start).count();

    m_lastLightCount = static_cast<int>(m_renderResources.lights.size());
    m_lastObjectCount = static_cast<int>(
        m_renderResources.submittedObjects.size() + m_renderResources.spatialCameraViewObjects.size()
    );

    m_renderResources.lights.clear();
    m_renderResources.submittedObjects.clear();
    m_renderResources.spatialCameraViewObjects.clear();

    m_currentRenderContext.scene = nullptr;
}

void Renderer::drawFullscreenQuad() {
    m_fullScreenQuad_vao.bind();
    GLCALL(glDrawArrays(GL_TRIANGLES, 0, 6));
}

void Renderer::fillDebugReport(DebugReport& report) const {
    report.beginGroup("Renderer Stats");
    report.addTimeMs("Total processing time", m_lastRenderTimeMs);
    report.addCounter("Shader cache", m_shaderManager.getProgramCount());
    report.addCounter("Handled objects", m_lastObjectCount);
    report.addCounter("Handled lights", m_lastLightCount);
    for (const std::unique_ptr<Renderpass>& pass : m_renderpasses) {
        pass->putDebugInfo(report);
    }
    report.endGroup();
}

void Renderer::setDebugPolygonModeEnabled(bool enabled) {
    for (const std::unique_ptr<Renderpass>& pass : m_renderpasses) {
        if (OpaqueRenderpass* passPtr = dynamic_cast<OpaqueRenderpass*>(pass.get())) {
            passPtr->setDebugPolygonModeEnabled(enabled);
        }
    }
}
