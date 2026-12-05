#include "PhysicsBody.h"

PhysicsBody::PhysicsBody(PhysicsBodyType type)
    : m_physicsBodyType(type),
      m_velocity(0.0f),
      m_accumulatedForces(0.0f),
      m_mass(1.0f),
      m_isGrounded(false),
      m_gravityEnabled(false),
      m_physicsEnabled(true) {}
