#ifndef TOOMANYBLOCKS_SHAPES_H
#define TOOMANYBLOCKS_SHAPES_H

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

struct OrientedBox {
    glm::vec3 center;
    glm::vec3 halfExtents;
    glm::quat orientation;

    static constexpr OrientedBox invalid() { return {glm::vec3(0), glm::vec3(-FLT_MAX), glm::quat(1, 0, 0, 0)}; }

    inline OrientedBox movedBy(const glm::vec3& delta) const { return {center + delta, halfExtents, orientation}; }

    inline OrientedBox scaledBy(float delta) const { return {center, halfExtents + delta, orientation}; }

    inline OrientedBox scaledBy(const glm::vec3& delta) const { return {center, halfExtents + delta, orientation}; }

    inline glm::vec3 size() const { return halfExtents * 2.0f; }

    inline float volume() const { return 8.0f * halfExtents.x * halfExtents.y * halfExtents.z; }

    inline float surfaceArea() const {
        glm::vec3 d = size();
        return 2.0f * (d.x * d.y + d.y * d.z + d.z * d.x);
    }

    inline bool contains(const glm::vec3& point) const {
        glm::vec3 localPoint = glm::inverse(orientation) * (point - center);
        return glm::all(glm::lessThanEqual(glm::abs(localPoint), halfExtents));
    }

    inline bool isInvalid() const { return *this == invalid(); }

    inline bool operator==(const OrientedBox& other) const {
        return center == other.center && halfExtents == other.halfExtents && orientation == other.orientation;
    }

    inline bool operator!=(const OrientedBox& other) const { return !(*this == other); }
};

#endif
