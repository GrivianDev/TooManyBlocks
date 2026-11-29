#include "CollisionResolve.h"

void resolvePositionsAlongNormal(
    PhysicsBody* bodyA,
    PhysicsBody* bodyB,
    const glm::vec3& collisionNormal,
    float penetration,
    float correctionPercent
) {
    float invMassA = bodyA ? bodyA->getInverseMass() : 0.0f;
    float invMassB = bodyB ? bodyB->getInverseMass() : 0.0f;

    float totalInvMass = invMassA + invMassB;
    if (totalInvMass <= 0.0f) return;

    float correctionMagnitude = std::max(penetration, 0.0f) * correctionPercent / totalInvMass;

    glm::vec3 correction = collisionNormal * correctionMagnitude;
    if (bodyA && invMassA > 0.0f) {
        Transform transform = bodyA->getLocalTransform();
        transform.translate(correction * invMassA);
        bodyA->setLocalTransform(transform);
    }
    if (bodyB && invMassB > 0.0f) {
        Transform transform = bodyB->getLocalTransform();
        transform.translate(-correction * invMassB);
        bodyB->setLocalTransform(transform);
    }
}

void resolveVelocitiesAlongNormal(PhysicsBody* bodyA, PhysicsBody* bodyB, const glm::vec3& collisionNormal) {
    float invMassA = bodyA ? bodyA->getInverseMass() : 0.0f;
    float invMassB = bodyB ? bodyB->getInverseMass() : 0.0f;

    float totalInverseMass = invMassA + invMassB;
    if (totalInverseMass <= 0.0f) return;

    glm::vec3 velocityA = bodyA ? bodyA->getVelocity() : glm::vec3(0.0f);

    glm::vec3 velocityB = bodyB ? bodyB->getVelocity() : glm::vec3(0.0f);

    // Normal points from B toward A.
    glm::vec3 relativeVelocity = velocityA - velocityB;

    float normalVelocity = glm::dot(relativeVelocity, collisionNormal);

    // Already separating or stationary along the normal.
    if (normalVelocity >= 0.0f) return;

    float impulseMagnitude = -normalVelocity / totalInverseMass;
    glm::vec3 impulse = collisionNormal * impulseMagnitude;

    if (bodyA && invMassA > 0.0f) bodyA->setVelocity(velocityA + impulse * invMassA);
    if (bodyB && invMassB > 0.0f) bodyB->setVelocity(velocityB - impulse * invMassB);
}
