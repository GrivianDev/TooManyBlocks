#include "BoxCollider.h"

BoxCollider::BoxCollider(const glm::vec3& center, const glm::vec3& halfExtents)
    : m_center(center), m_halfExtents(halfExtents) {
    setLocalBounds({m_center - m_halfExtents, m_center + m_halfExtents});
}

OrientedBox BoxCollider::getLocalShape() const {
    const Transform& localTr = getLocalTransform();

    OrientedBox localBox;
    localBox.center = glm::vec3(localTr.getModelMatrix() * glm::vec4(m_center, 1.0f));
    localBox.halfExtents = m_halfExtents * localTr.getScale();
    localBox.orientation = localTr.getRotationQuat();
    return localBox;
}

OrientedBox BoxCollider::getWorldShape() const {
    const Transform& localTr = getGlobalTransform();

    OrientedBox worldBox;
    worldBox.center = glm::vec3(localTr.getModelMatrix() * glm::vec4(m_center, 1.0f));
    worldBox.halfExtents = m_halfExtents * localTr.getScale();
    worldBox.orientation = localTr.getRotationQuat();
    return worldBox;
}
