#include "Entity.h"

Entity::Entity() : PhysicsBody(PhysicsBodyType::Dynamic) {}

Entity::~Entity() {
    if (m_controller) {
        m_controller->unpossess();
    }
}

void Entity::update(float deltaTime) {
    if (isPossessed()) {
        m_controller->update(deltaTime);
    }
}
