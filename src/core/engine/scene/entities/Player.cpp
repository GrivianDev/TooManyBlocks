#include "Player.h"

Player::Player() : m_camera(std::make_shared<Camera>(45.0f, 950.0f / 540.0f)), m_reach(6.0f) {
    attachChild(m_camera.get());
    Transform cameraTr = m_camera->getLocalTransform();
    cameraTr.translate(glm::vec3(0, 1.5, 0));
    m_camera->setLocalTransform(cameraTr);

    enableMovement();
    m_movementModule->setMovementMode(MovementMode::Walk);
    setGravityEnabled(true);
    setPhysicsEnabled(true);
}
