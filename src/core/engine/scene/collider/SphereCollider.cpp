#include "SphereCollider.h"

SphereCollider::SphereCollider(const glm::vec3& center, float radius) : m_sphere({center, radius}) {
    setLocalBounds({center - radius, center + radius});
}

BoundingSphere SphereCollider::getLocalShape() const {
    const Transform& localTr = getLocalTransform();

    BoundingSphere localSphere;
    localSphere.center = glm::vec3(localTr.getModelMatrix() * glm::vec4(m_sphere.center, 1.0f));
    localSphere.radius = m_sphere.radius * localTr.getScale();
    return localSphere;
}

BoundingSphere SphereCollider::getWorldShape() const {
    const Transform& localTr = getGlobalTransform();

    BoundingSphere worldSphere;
    worldSphere.center = glm::vec3(localTr.getModelMatrix() * glm::vec4(m_sphere.center, 1.0f));
    worldSphere.radius = m_sphere.radius * localTr.getScale();
    return worldSphere;
}
