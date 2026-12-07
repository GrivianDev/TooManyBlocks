#include "PlayerController.h"

#include <GLFW/glfw3.h>

#include "Application.h"
#include "engine/rendering/camera/Camera.h"
#include "engine/scene/Axis.h"
#include "engine/scene/Transform.h"
#include "engine/scene/entities/Player.h"
#include "engine/scene/Scene.h"
#include "engine/scene/physics/collision/Linetrace.h"
#include "game/world/Chunk.h"
#include "game/GameInstance.h"

PlayerController::PlayerController() : m_cameraPitch(0.0f), m_playerNeedsReadjustment(true) {
    Application::getContext()->inputManager->keyAdapter()->addObserver(this);
    Application::getContext()->inputManager->mouseAdapter()->addObserver(this);
}

PlayerController::~PlayerController() {
    Application::getContext()->inputManager->keyAdapter()->removeObserver(this);
    Application::getContext()->inputManager->mouseAdapter()->removeObserver(this);
}

void PlayerController::notify(KeyEvent event, KeyEventData data) {
    keyStates[data.keycode] = event == KeyEvent::ButtonDown;
}

void PlayerController::notify(MousEvent event, MouseEventData data) {
    if (!keyStates[GLFW_KEY_LEFT_ALT] && event == MousEvent::Move) {
        if (Player* pl = dynamic_cast<Player*>(m_possessedEntity)) {
            float pitchDelta = static_cast<float>(-data.delta.y) * 0.25f;
            float yawDelta = static_cast<float>(-data.delta.x) * 0.25f;

            float newPitch = std::clamp(m_cameraPitch + pitchDelta, -89.0f, 89.0f);
            float allowedPitchDelta = newPitch - m_cameraPitch;
            m_cameraPitch += allowedPitchDelta;

            Transform tr = pl->getCamera()->getLocalTransform();
            tr.rotate(yawDelta, WorldUp);
            tr.rotate(allowedPitchDelta, tr.getRight());
            pl->getCamera()->setLocalTransform(tr);
        }
    } else if (event == MousEvent::ButtonDown || event == MousEvent::ButtonUp) {
        if (!keyStates[GLFW_KEY_LEFT_ALT]) {
            if (!keyStates[GLFW_MOUSE_BUTTON_LEFT] && data.key.code == GLFW_MOUSE_BUTTON_LEFT &&
                event == MousEvent::ButtonDown) {
                // Block breaking logic
                ApplicationContext* context = Application::getContext();
                if (Player* pl = dynamic_cast<Player*>(m_possessedEntity)) {
                    if (pl->isFocusingBlock()) {
                        context->instance->m_world->setBlock(pl->getFocusedBlock(), AIR);
                    }
                }
            }
        }

        keyStates[data.key.code] = event == MousEvent::ButtonDown;
    }
}

void PlayerController::update(float deltaTime) {
    if (Player* pl = dynamic_cast<Player*>(m_possessedEntity)) {
        ApplicationContext* context = Application::getContext();

        // Check if player needs to moved up when beeing in unloeded terrain
        glm::ivec3 chunkPos = Chunk::worldToChunkOrigin(pl->getGlobalTransform().getPosition());
        Chunk* chunk = context->instance->m_world->getChunk(chunkPos);
        if (!m_playerNeedsReadjustment) {
            m_playerNeedsReadjustment = chunk == nullptr;
        }
        if (m_playerNeedsReadjustment) {
            if (chunk) {
                for (int y = 0; y < CHUNK_HEIGHT - 1; y++) {
                    if (chunk->blocks()[chunkBlockIndex(0, y, 0)].type == AIR &&
                        chunk->blocks()[chunkBlockIndex(0, y + 1, 0)].type == AIR) {
                        Transform playerTr = pl->getLocalTransform();
                        playerTr.setPosition(glm::vec3(0.5f, chunkPos.y + y + 0.1f, 0.5f));
                        pl->setLocalTransform(playerTr);
                        m_playerNeedsReadjustment = false;
                        break;
                    }
                }
                if (m_playerNeedsReadjustment) {
                    // Move up into next chunk
                    Transform playerTr = pl->getLocalTransform();
                    playerTr.setPosition(glm::vec3(0.5f, chunkPos.y + CHUNK_HEIGHT + 0.1f, 0.5f));
                    pl->setLocalTransform(playerTr);
                }
            }
        } else {
            // Movement logic
            if (!keyStates[GLFW_KEY_LEFT_ALT]) {
                const Transform camGlobTransform = pl->getCamera()->getGlobalTransform();
                const Transform& camTransform = pl->getCamera()->getLocalTransform();
                float speed = 4.0f;
                MovementMode currMode = pl->getMovementModule()->getMovementMode();
                if (keyStates[GLFW_KEY_LEFT_SHIFT] && currMode != MovementMode::Fly) {
                    speed *= 2.5f;
                }

                // Adjust input direction based on key states
                glm::vec3 dir(0.0f);
                if (keyStates[GLFW_KEY_W]) dir += camTransform.getForward();
                if (keyStates[GLFW_KEY_S]) dir -= camTransform.getForward();
                if (keyStates[GLFW_KEY_D]) dir += camTransform.getRight();
                if (keyStates[GLFW_KEY_A]) dir -= camTransform.getRight();

                if (currMode == MovementMode::Spectator) {
                    // Additional controls as spectator
                    if (keyStates[GLFW_KEY_SPACE]) dir += WorldUp;
                    if (keyStates[GLFW_KEY_LEFT_CONTROL]) dir -= WorldUp;
                } else if (currMode == MovementMode::Walk) {
                    // Jump logic
                    if (keyStates[GLFW_KEY_SPACE] && pl->isGrounded()) {
                        pl->addImpulse(WorldUp * 5.0f);
                    }
                }
                if (glm::length(dir) <= 0.0f) {
                    speed = 0.0f;
                }

                pl->getMovementModule()->setInputDirection(dir);
                pl->getMovementModule()->setMovementSpeed(speed);

                // Block focus logic
                TraceHit hit{};
                if (Scene* scene = pl->getScene()) {
                    hit = scene->physics().lineTraceSingle(
                        camGlobTransform.getPosition(),
                        camGlobTransform.getForward() * pl->getReachDistance(),
                        TraceParams::only(TERRAIN_COLLISION_CHANNEL)
                    );
                }
                pl->setIsFocusingBlock(hit.hit);
                if (hit.hit) {
                    pl->setFocusedBlock(hit.block);
                }
            }
        }
    }
}
