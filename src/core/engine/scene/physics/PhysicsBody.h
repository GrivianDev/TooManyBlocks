#ifndef TOOMANYBLOCKS_PHYSICSBODY_H
#define TOOMANYBLOCKS_PHYSICSBODY_H

#include <glm/glm.hpp>

#include "engine/scene/SceneComponent.h"

enum class PhysicsBodyType {
    Static,
    Kinematic,
    Dynamic,
};

class PhysicsBody : public SceneComponent {
private:
    PhysicsBodyType m_physicsBodyType;
    glm::vec3 m_velocity;
    glm::vec3 m_accumulatedForces;

    float m_mass;
    bool m_isGrounded;
    bool m_gravityEnabled;

    bool m_physicsEnabled;

public:
    PhysicsBody(PhysicsBodyType type);
    virtual ~PhysicsBody() = default;

    inline PhysicsBodyType getPhysicsBodyType() const { return m_physicsBodyType; }
    inline const glm::vec3& getVelocity() const { return m_velocity; }
    inline const glm::vec3& getAccumulatedForces() const { return m_accumulatedForces; }
    inline float getMass() const { return m_mass; }
    inline float getInverseMass() const {
        if (m_physicsBodyType != PhysicsBodyType::Dynamic || m_mass <= 0.0f) return 0.0f;
        return 1.0f / m_mass;
    }
    inline bool isGrounded() const { return m_isGrounded; }
    inline bool isGravityEnabled() const { return m_gravityEnabled; }
    inline bool isPhysicsEnabled() const { return m_physicsEnabled; }

    inline void setPhysicsBodyType(PhysicsBodyType type) { m_physicsBodyType = type; }
    inline void setVelocity(const glm::vec3& velocity) { m_velocity = velocity; }
    inline void setAccumulatedForces(const glm::vec3& forces) { m_accumulatedForces = forces; }
    inline void setGrounded(bool grounded) { m_isGrounded = grounded; }
    inline void setGravityEnabled(bool enabled) { m_gravityEnabled = enabled; }
    inline void setPhysicsEnabled(bool enabled) { m_physicsEnabled = enabled; }

    inline void addImpulse(const glm::vec3& impulse) { m_velocity += impulse / m_mass; }
    inline void addForce(const glm::vec3& force) { m_accumulatedForces += force; }
};

#endif
