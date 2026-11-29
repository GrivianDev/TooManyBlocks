#include "GameInstance.h"

#include <GL/glew.h>

#include <memory>

#include "Application.h"
#include "Logger.h"
#include "engine/animation/AnimationClipPlayer.h"
#include "engine/animation/AnimationStateMachine.h"
#include "engine/animation/BlendSpacePlayer1D.h"
#include "engine/animation/BoneMask.h"
#include "engine/assets/AssetManager.h"
#include "engine/assets/EngineAssets.h"
#include "engine/geometry/BoundingVolume.h"
#include "engine/rendering/Renderer.h"
#include "engine/rendering/material/Material.h"
#include "engine/rendering/opengl/Shader.h"
#include "engine/rendering/opengl/Texture.h"
#include "engine/rendering/opengl/TransformFeedbackShader.h"
#include "engine/rendering/particles/ParticleSystem.h"
#include "engine/scene/collider/BoxCollider.h"
#include "engine/scene/entities/controllers/PlayerController.h"
#include "engine/scene/lights//PointLight.h"
#include "engine/scene/lights//Spotlight.h"
#include "engine/scene/lights/DirectionalLight.h"
#include "engine/scene/renderables/SkeletalMesh.h"
#include "engine/scene/renderables/StaticMesh.h"
#include "engine/scene/renderables/Wireframe.h"
#include "foundation/threading/Future.h"

GameInstance::GameInstance() : m_playerController(nullptr), m_player(nullptr), m_world(nullptr) {
    loadSettings(gameSettings);
}

GameInstance::~GameInstance() {
    saveSettings(gameSettings);
    deinitWorld();
}

void GameInstance::initializeWorld(World* newWorld) {
    if (m_world == nullptr) {
        gameState.deltaTime = 0.0f;
        gameState.elapsedGameTime = 0.0f;

        m_world = newWorld;
        m_world->setChunkLoadingDistance(gameSettings.graphics.renderDistance);

        Scene& scene = m_world->scene();

        m_player = scene.create<Player>();
        m_playerController = new PlayerController;
        m_playerController->possess(m_player);

        Collider* playerCollider = scene.create<Collider>();
        playerCollider->setLocalBounds({glm::vec3(-0.4f, 0.0f, -0.4f), glm::vec3(0.4f, 0.8f, 0.4f)});
        playerCollider->setCollisionEnabled(true);
        m_player->attachChild(playerCollider);

        std::shared_ptr<Material> colliderVisualizerMaterial = std::make_shared<Material>();
        colliderVisualizerMaterial->lit = false;
        colliderVisualizerMaterial->castShadows = false;
        colliderVisualizerMaterial->baseColor = glm::vec4(1.0f);

        Wireframe* playerColliderVisualizer = scene.create<Wireframe>(
            Wireframe::fromBoundigBox(playerCollider->getLocalBounds())
        );
        playerColliderVisualizer->assignMaterial(colliderVisualizerMaterial);
        playerCollider->attachChild(playerColliderVisualizer);

        AudioEngine* audio = Application::getContext()->audioEngine;
        m_worldMusic = audio->playStreamed("res/audio/music/Deep Relaxation.mp3");
        audio->setBus(m_worldMusic, MUSIC_BUS);
        audio->setLooping(m_worldMusic, true);

        AssetManager* assets = Application::getContext()->assets;

        PointLight* pointLight = scene.create<PointLight>(glm::vec3(1.0f), 1.0f, 6.5f);
        pointLight->setCastsShadows(true);
        pointLight->setShadowPriority(1);

        {
            Transform transform = pointLight->getLocalTransform();
            transform.setPosition({1.5f, 7.0f, 0.5f});
            transform.lookAt({0.0f, 5.0f, -4.0f});
            pointLight->setLocalTransform(transform);
        }

        for (int i = 0; i < 5; i++) {
            Spotlight* spotLight = scene.create<Spotlight>(glm::vec3(1.0f), 1.0f, 45.0f, 10.0f);
            spotLight->setInnerCutoffAngle(25);
            spotLight->setCastsShadows(true);
            spotLight->setShadowPriority(1);

            Transform transform = spotLight->getLocalTransform();
            transform.setPosition({15.0f + (i * 10.0f), 8.0f, 0.0f});
            transform.lookAt({14.0f + (i * 10.0f), 4.0f, -4.0f});
            spotLight->setLocalTransform(transform);
        }

        DirectionalLight* directionalLight = scene.create<DirectionalLight>(glm::vec3(1.0f, 0.86f, 0.25f), 0.5f);
        directionalLight->setCastsShadows(true);
        directionalLight->setShadowDistance(110);
        directionalLight->setCascadeCount(4);

        {
            Transform transform = directionalLight->getLocalTransform();
            transform.setPosition({15.0f, 8.0f, 0.0f});
            transform.lookAt({14.0f, 4.0f, -4.0f});
            directionalLight->setLocalTransform(transform);
        }

        std::shared_ptr<Material> testBlockMaterial1 = std::make_shared<Material>();
        testBlockMaterial1->baseColorTexture = assets->request<Texture>(Assets::Texture::TESTBLOCK_TEXTURE);
        testBlockMaterial1->occludes = true;

        std::shared_ptr<Material> testBlockMaterial2 = std::make_shared<Material>();
        testBlockMaterial2->surface = MaterialSurface::Transparent;
        testBlockMaterial2->baseColor = glm::vec4(1, 0, 0, 0.5);
        testBlockMaterial2->castShadows = false;
        testBlockMaterial2->occludes = false;

        std::shared_ptr<Material> testBlockMaterial3 = std::make_shared<Material>();
        testBlockMaterial3->surface = MaterialSurface::Transparent;
        testBlockMaterial3->baseColor = glm::vec4(0, 1, 0, 0.35);
        testBlockMaterial3->castShadows = false;
        testBlockMaterial3->occludes = false;

        Future<StaticMesh::Asset> testUnitBlockAsset = assets->request<StaticMesh::Asset>(
            Assets::Model::TEST_UNIT_BLOCK
        );

        StaticMesh* mesh1 = scene.create<StaticMesh>(testUnitBlockAsset, testBlockMaterial1);
        Collider* testBlockCollider = scene.create<BoxCollider>(glm::vec3(0.0f));

        Transform cTr = testBlockCollider->getLocalTransform();
        cTr.setScale(2.0f);
        testBlockCollider->setLocalTransform(cTr);
        
        Wireframe* testBlockColliderVisualizer = scene.create<Wireframe>(
            Wireframe::fromBoundigBox(testBlockCollider->getLocalBounds())
        );
        testBlockColliderVisualizer->assignMaterial(colliderVisualizerMaterial);

        testBlockCollider->attachChild(testBlockColliderVisualizer);
        mesh1->attachChild(testBlockCollider);
        mesh1->setName("MyTestRootBlock1");

        StaticMesh* mesh2 = scene.create<StaticMesh>(testUnitBlockAsset, testBlockMaterial2);
        mesh2->setName("MyTestRootBlock2");

        StaticMesh* mesh3 = scene.create<StaticMesh>(testUnitBlockAsset, testBlockMaterial3);
        mesh3->setName("MyTestRootBlock3");

        {
            Transform transform = mesh1->getLocalTransform();
            transform.setPosition(glm::vec3(-1.0f, 7.0f, 0.0f));
            mesh1->setLocalTransform(transform);
        }

        mesh1->attachChild(mesh2, AttachRule::Full);

        {
            Transform transform = mesh2->getLocalTransform();
            transform.translate(glm::vec3(0.0f, 3.0f, 0.0f));
            mesh2->setLocalTransform(transform);
        }

        mesh2->attachChild(mesh3, AttachRule::Full);

        {
            Transform transform = mesh3->getLocalTransform();
            transform.translate(glm::vec3(0.0f, 1.0f, 1.0f));
            mesh3->setLocalTransform(transform);
        }

        std::shared_ptr<Material> focusedBlockOutlineMaterial = std::make_shared<Material>();
        focusedBlockOutlineMaterial->lit = false;
        focusedBlockOutlineMaterial->castShadows = false;
        focusedBlockOutlineMaterial->baseColor = glm::vec4(0.1f, 0.1f, 0.1f, 0.5f);

        Wireframe* focusedBlockOutline = scene.create<Wireframe>(
            Wireframe::fromBoundigBox({glm::vec3(-0.005), glm::vec3(1.005)})
        );
        focusedBlockOutline->addTag("FocusBlockOutline");
        focusedBlockOutline->assignMaterial(focusedBlockOutlineMaterial);
        focusedBlockOutline->setLineWidth(3.5f);

        std::shared_ptr<Material> humanoidMaterial = std::make_shared<Material>();
        humanoidMaterial->baseColorTexture = assets->request<Texture>(Assets::Texture::HUMANOID_TEXTURE);
        humanoidMaterial->castShadows = true;
        humanoidMaterial->occludes = true;
        humanoidMaterial->lit = true;

        Future<SkeletalMesh::Asset> humanoidAsset = assets->request<SkeletalMesh::Asset>(Assets::Model::HUMANOID);

        SkeletalMesh* skeletalMesh1 = scene.create<SkeletalMesh>(humanoidAsset, humanoidMaterial);
        skeletalMesh1->setName("MySkeletalMesh1");

        {
            Transform transform = skeletalMesh1->getLocalTransform();
            transform.setPosition({3.0f, 6.5f, -2.0f});
            transform.setScale(0.2f);
            skeletalMesh1->setLocalTransform(transform);
        }

        std::shared_ptr<Material> flyMaterial = std::make_shared<Material>();
        flyMaterial->baseColorTexture = assets->request<Texture>(Assets::Texture::TESTFLY_TEXTURE);
        flyMaterial->occludes = true;

        Future<SkeletalMesh::Asset> cuteFlyAsset = assets->request<SkeletalMesh::Asset>(Assets::Model::TESTFLY);

        SkeletalMesh* skeletalMesh2 = scene.create<SkeletalMesh>(cuteFlyAsset, flyMaterial);
        skeletalMesh2->setName("MySkeletalMesh2");

        {
            Transform transform = skeletalMesh2->getLocalTransform();
            transform.setPosition({-4.0f, 8.0f, -2.0f});
            transform.setScale(0.5f);
            transform.lookAt(skeletalMesh1->getLocalTransform().getPosition());
            skeletalMesh2->setLocalTransform(transform);
        }

        // Particles
        ParticleSystem* particles = scene.create<ParticleSystem>(std::vector<GenericGPUParticleModule>{
            ParticleModules::SpawnRate(50.0f),
            ParticleModules::SpawnBurst(3.0f, 200.0f),
            ParticleModules::SphereSpawn(0.5f),
            ParticleModules::Turbulence(50.0f),
            ParticleModules::InitialVelocityInCone(6.0f, 10.0f, glm::vec3(1.0f, 2.0f, 0.5f), 15.0f),
            ParticleModules::Acceleration(glm::vec3(0, -9.86f, 0)),
            ParticleModules::InitialLifetime(1.5f, 3.0f),
            ParticleModules::SizeOverLife({{0.5f, 1.0f}, {1.0f, 0.0f}}),
            ParticleModules::AnimatedTexture(4, 7, 3, 0.2f),
            ParticleModules::ColorOverLife(
                {{0.0f, glm::vec3(1, 1, 0.5)}, {0.5f, glm::vec3(0.5, 1, 0.5)}, {1.0f, glm::vec3(0, 0.5, 1)}}
            ),
        });

        std::shared_ptr<Material> particleMaterial = std::make_shared<Material>();
        particleMaterial->baseColorTexture = assets->request<Texture>(Assets::Texture::BLOCK_TEX_ATLAS);
        particleMaterial->lit = false;
        particleMaterial->castShadows = false;

        particles->assignMaterial(particleMaterial);

        {
            Transform transform = particles->getLocalTransform();
            transform.setPosition(glm::vec3(10.0f, 12.0f, 5.0f));
            particles->setLocalTransform(transform);
        }
    }
}

void GameInstance::deinitWorld() {
    if (m_playerController) {
        delete m_playerController;
        m_playerController = nullptr;
    }
    m_player = nullptr;
    if (m_world) {
        try {
            Application::getContext()->audioEngine->stop(m_worldMusic);
            m_world->syncedSaveChunks();
        } catch (const std::exception& e) {
            lgr::lout.error(e.what());
        }
        delete m_world;
        m_world = nullptr;
    }
}

void GameInstance::pushWorldRenderData() {
    ApplicationContext* context = Application::getContext();
    context->renderer->setViewport(m_player->getCamera().get());
    for (Light* light : m_world->scene().getAll<Light>()) {
        context->renderer->submitLight(light);
    }
    for (Renderable* sceneObject : m_world->scene().getAll<Renderable>()) {
        if (!sceneObject->isCullable()) {
            context->renderer->submitRenderable(sceneObject);
        }
    }
    context->renderer->setScene(&m_world->scene());
}

void GameInstance::update(float deltaTime) {
    // A bunch of debug / showcase stuff
    static float accumulatorToggle = 0.0f;
    accumulatorToggle += deltaTime;

    static float blendDirection = -1.0f;

    gameState.deltaTime = deltaTime;
    gameState.elapsedGameTime += deltaTime;

    if (SceneComponent* mesh1 = m_world->scene().findByName("MyTestRootBlock1")) {
        Transform transform = mesh1->getLocalTransform();
        transform.rotate(10.0f * deltaTime, WorldUp);
        mesh1->setLocalTransform(transform);
    }

    if (SceneComponent* mesh3 = m_world->scene().findByName("MyTestRootBlock3")) {
        Transform transform = mesh3->getLocalTransform();
        transform.rotate(2.0f * deltaTime, WorldUp);
        mesh3->setLocalTransform(transform);
    }

    m_world->updateChunks(m_player->getGlobalTransform().getPosition());
    m_world->update(deltaTime);

    SkeletalMesh* skeletalMesh = static_cast<SkeletalMesh*>(m_world->scene().findByName("MySkeletalMesh1"));
    if (skeletalMesh && accumulatorToggle > 5.0f) {
        if (skeletalMesh->hasTag("ShouldRun")) {
            skeletalMesh->removeTag("ShouldRun");
        } else {
            skeletalMesh->addTag("ShouldRun");
        }
        accumulatorToggle = 0.0f;
    }
    if (skeletalMesh) {
        skeletalMesh->testValue += blendDirection * deltaTime * 0.1f;

        if (skeletalMesh->testValue >= 1.0f) {
            skeletalMesh->testValue = 1.0f;
            blendDirection = -1.0f;
        } else if (skeletalMesh->testValue <= 0.0f) {
            skeletalMesh->testValue = 0.0f;
            blendDirection = 1.0f;
        }
    }

    if (skeletalMesh->isReady() && !skeletalMesh->getAnimationController()) {
        std::unique_ptr<AnimationController> controller = std::make_unique<AnimationController>(skeletalMesh);

        std::unique_ptr<AnimationClipPlayer> idlePlayer = std::make_unique<AnimationClipPlayer>();
        idlePlayer->play(skeletalMesh->getAnimation("Idle"), true);

        std::unique_ptr<AnimationClipPlayer> walkPlayer = std::make_unique<AnimationClipPlayer>();
        walkPlayer->play(skeletalMesh->getAnimation("Walk"), true);

        std::unique_ptr<AnimationClipPlayer> runPlayer = std::make_unique<AnimationClipPlayer>();
        runPlayer->play(skeletalMesh->getAnimation("Run"), true);

        // Blendspace
        std::unique_ptr<BlendSpacePlayer1D> blendSpace = std::make_unique<BlendSpacePlayer1D>(
            skeletalMesh, [](const SkeletalMesh* owner) { return owner->testValue; }
        );
        blendSpace->setSpeed(2.0f);
        blendSpace->addSample(0.0f, std::move(idlePlayer));
        blendSpace->addSample(0.5f, std::move(walkPlayer));
        blendSpace->addSample(1.0f, std::move(runPlayer));

        std::unique_ptr<AnimationClipPlayer> idlePlayer2 = std::make_unique<AnimationClipPlayer>();
        idlePlayer2->play(skeletalMesh->getAnimation("Idle"), true);
        std::unique_ptr<AnimationClipPlayer> runPlayer2 = std::make_unique<AnimationClipPlayer>();
        runPlayer2->play(skeletalMesh->getAnimation("Run"), true);

        // State machine
        std::unique_ptr<AnimationStateMachine> stateMachine = std::make_unique<AnimationStateMachine>(skeletalMesh);
        stateMachine->addState("IdleState", std::move(idlePlayer2));
        stateMachine->addState("RunState", std::move(runPlayer2));

        stateMachine->addTransition(
            "IdleState", "RunState", [](const SkeletalMesh* owner) { return owner->hasTag("ShouldRun"); }, 2.0f
        );
        stateMachine->addTransition(
            "RunState", "IdleState", [](const SkeletalMesh* owner) { return !owner->hasTag("ShouldRun"); }, 0.5f
        );
        stateMachine->transitionTo("IdleState");

        AnimationLayer& layer1 = controller->addLayer(std::move(stateMachine));
        BoneMask torsoMask = BoneMask::hierarchy(skeletalMesh->getAssetHandle().value().nodeArray, "Torso");
        layer1.setMask(torsoMask);

        AnimationLayer& layer2 = controller->addLayer(std::move(blendSpace));
        layer2.setMask(~torsoMask);

        skeletalMesh->setAnimationController(std::move(controller));
    }

    SkeletalMesh* fly = static_cast<SkeletalMesh*>(m_world->scene().findByName("MySkeletalMesh2"));
    if (fly->isReady() && !fly->getAnimationController()) {
        std::unique_ptr<AnimationController> controller = std::make_unique<AnimationController>(fly);

        std::unique_ptr<AnimationClipPlayer> idlePlayer = std::make_unique<AnimationClipPlayer>();
        idlePlayer->play(fly->getAnimation("Idle"), true);
        idlePlayer->setSpeed(3.0f);

        AnimationLayer& layer1 = controller->addLayer(std::move(idlePlayer));
        layer1.setMask(BoneMask::wholeBody(fly->getNodeCount()));

        fly->setAnimationController(std::move(controller));
    }

    SceneComponent* blockOutline = m_world->scene().findByTag("FocusBlockOutline");
    blockOutline->setVisible(m_player->isFocusingBlock());
    {
        Transform transform = blockOutline->getLocalTransform();
        transform.setPosition(m_player->getFocusedBlock());
        blockOutline->setLocalTransform(transform);
    }
}