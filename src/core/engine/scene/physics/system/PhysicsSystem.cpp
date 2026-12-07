#include "PhysicsSystem.h"

#include "engine/scene/Scene.h"

static constexpr float GRAVITY = 9.81f;

static constexpr float GEOMETRIC_CONTACT_TOLERANCE = 0.001f;
static constexpr float MIN_IMPACT_TIME_THRESHOLD = 0.0001f;
static constexpr unsigned int MAX_CONTACT_SOLVE_ITERATIONS = 8;
static constexpr unsigned int MAX_TOI_SOLVE_ITERATIONS = 16;

glm::vec3 PhysicsSystem::deriveAccelerationFor(const Entity* entity) {
    if (const MovementModule* movement = entity->getMovementModule()) {
        MovementMode mode = movement->getMovementMode();

        const glm::vec3& input = movement->getInputDirection();

        glm::vec3 desiredVelocity(0.0f);

        switch (mode) {
            case MovementMode::Walk:
                desiredVelocity = glm::vec3(input.x, 0.0f, input.z) * movement->getMovementSpeed();
                break;

            case MovementMode::Fly:
            case MovementMode::Spectator: desiredVelocity = input * movement->getMovementSpeed(); break;

            case MovementMode::Swim:
                // TODO Implement swimming rules later.
                return glm::vec3(0.0f);
        }

        glm::vec3 velocityDelta = desiredVelocity - entity->getVelocity();

        if (mode == MovementMode::Walk) velocityDelta.y = 0.0f;

        return velocityDelta * movement->getResponsiveness();
    }
    return glm::vec3(0.0f);
}

void PhysicsSystem::prepareBodies(const std::vector<PhysicsBody*>& bodies, float deltaTime) {
    for (PhysicsBody* body : bodies) {
        if (!body->isPhysicsEnabled() || body->getPhysicsBodyType() != PhysicsBodyType::Dynamic) continue;

        glm::vec3 acceleration = body->getAccumulatedForces() / body->getMass();

        if (body->isGravityEnabled() && !body->isGrounded()) acceleration.y -= GRAVITY;

        if (Entity* entity = dynamic_cast<Entity*>(body)) {
            acceleration += deriveAccelerationFor(entity);
        }

        body->setVelocity(body->getVelocity() + acceleration * deltaTime);
    }
}

PhysicsSystem::PhysicsSystem(Scene* owningScene)
    : m_owningScene(owningScene),
      m_contactSolver(&m_detector),
      m_toiSolver(&m_detector),
      m_overlapSolver(&m_detector),
      m_lineTracer(owningScene) {
    m_detector.setGeometricTolerance(GEOMETRIC_CONTACT_TOLERANCE);
    m_contactSolver.setMaxSolveIterations(MAX_CONTACT_SOLVE_ITERATIONS);
    m_toiSolver.setMaxSolveIterations(MAX_TOI_SOLVE_ITERATIONS);
    m_toiSolver.setMinImpactTimeThreshold(MIN_IMPACT_TIME_THRESHOLD);
}

void PhysicsSystem::update(float deltaTime) {
    const std::vector<PhysicsBody*>& physicsBodies = m_owningScene->getAll<PhysicsBody>();
    const std::vector<Collider*>& colliders = m_owningScene->getAll<Collider>();

    prepareBodies(physicsBodies, deltaTime);

    m_contactSolver.solve(colliders, m_owningScene);
    m_toiSolver.solve(physicsBodies, colliders, m_owningScene, deltaTime);

    // The overlap state cant change without time passing
    if (deltaTime <= 0.0f) return;

    m_owningScene->updateSpatialDirtyComponents();
    m_overlapSolver.solve(m_toiSolver.getSweptOverlaps());
}

TraceHit PhysicsSystem::lineTraceSingle(
    const glm::vec3& start,
    const glm::vec3& delta,
    const TraceParams& params
) const {
    return m_lineTracer.single(start, delta, params);
}

std::vector<TraceHit> PhysicsSystem::lineTraceMulti(
    const glm::vec3& start,
    const glm::vec3& delta,
    const TraceParams& params
) const {
    return m_lineTracer.multi(start, delta, params);
}

bool PhysicsSystem::lineTraceTest(const glm::vec3& start, const glm::vec3& delta, const TraceParams& params) const {
    return m_lineTracer.test(start, delta, params);
}
