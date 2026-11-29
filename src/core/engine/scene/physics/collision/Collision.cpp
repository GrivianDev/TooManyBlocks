#include "Collision.h"

#include <cfloat>

static constexpr const glm::vec3 allFaceNormals[6] = {
    glm::vec3(-1.0f, 0.0f, 0.0f),
    glm::vec3(1.0f, 0.0f, 0.0f),
    glm::vec3(0.0f, -1.0f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f),
    glm::vec3(0.0f, 0.0f, -1.0f),
    glm::vec3(0.0f, 0.0f, 1.0f)
};

static glm::vec3 getSupportPoint(const OrientedBox& box, const glm::vec3 axes[3], const glm::vec3& direction) {
    glm::vec3 point = box.center;
    for (int i = 0; i < 3; i++) {
        float sign = glm::dot(axes[i], direction) >= 0.0f ? 1.0f : -1.0f;
        point += axes[i] * box.halfExtents[i] * sign;
    }
    return point;
}

static glm::vec3 getSupportPoint(const BoundingBox& bounds, const glm::vec3& direction) {
    return glm::vec3(
        direction.x >= 0.0f ? bounds.max.x : bounds.min.x,
        direction.y >= 0.0f ? bounds.max.y : bounds.min.y,
        direction.z >= 0.0f ? bounds.max.z : bounds.min.z
    );
}

CollisionResult collidePointAndBounds(const glm::vec3& point, const BoundingBox& bounds, float geometricTolerance) {
    if (bounds.isInvalid()) return {};

    BoundingBox expandedBounds = bounds.extendedBy(geometricTolerance);
    if (!expandedBounds.isPointInside(point)) return {};

    // Find the closest face on the original bounds
    float distances[6] = {
        point.x - bounds.min.x,
        bounds.max.x - point.x,
        point.y - bounds.min.y,
        bounds.max.y - point.y,
        point.z - bounds.min.z,
        bounds.max.z - point.z
    };

    int closestFace = 0;

    for (int i = 1; i < 6; i++) {
        if (distances[i] < distances[closestFace]) {
            closestFace = i;
        }
    }

    CollisionPoint collisionPoint{};
    collisionPoint.normal = allFaceNormals[closestFace];

    // Positive penetration means inside the original bounds.
    // Zero means touching or within geometric tolerance.
    collisionPoint.penetration = std::max(0.0f, distances[closestFace]);

    collisionPoint.position = point;

    switch (closestFace) {
        case 0: collisionPoint.position.x = bounds.min.x; break;
        case 1: collisionPoint.position.x = bounds.max.x; break;
        case 2: collisionPoint.position.y = bounds.min.y; break;
        case 3: collisionPoint.position.y = bounds.max.y; break;
        case 4: collisionPoint.position.z = bounds.min.z; break;
        case 5: collisionPoint.position.z = bounds.max.z; break;
    }

    return {true, {collisionPoint}};
}

CollisionResult collideSphereAndBounds(
    const BoundingSphere& sphere,
    const BoundingBox& bounds,
    float geometricTolerance
) {
    if (sphere.isInvalid() || bounds.isInvalid()) return {};

    // Closest point on the original AABB.
    glm::vec3 closestPoint(glm::clamp(sphere.center, bounds.min, bounds.max));

    glm::vec3 difference = sphere.center - closestPoint;
    float distanceSquared = glm::dot(difference, difference);
    float allowedDistance = sphere.radius + geometricTolerance;

    if (distanceSquared > allowedDistance * allowedDistance) {
        return {};
    }

    CollisionPoint collisionPoint{};
    if (distanceSquared > 0.0f) {
        float distance = std::sqrt(distanceSquared);

        collisionPoint.normal = difference / distance;
        collisionPoint.position = closestPoint;
        collisionPoint.penetration = std::max(0.0f, sphere.radius - distance);
    } else {
        // Sphere center is inside the AABB.
        // Find the nearest face to determine the exit direction.
        float distances[6] = {
            sphere.center.x - bounds.min.x,
            bounds.max.x - sphere.center.x,
            sphere.center.y - bounds.min.y,
            bounds.max.y - sphere.center.y,
            sphere.center.z - bounds.min.z,
            bounds.max.z - sphere.center.z
        };

        int closestFace = 0;

        for (int i = 1; i < 6; i++) {
            if (distances[i] < distances[closestFace]) {
                closestFace = i;
            }
        }

        collisionPoint.normal = allFaceNormals[closestFace];
        collisionPoint.position = sphere.center;

        switch (closestFace) {
            case 0: collisionPoint.position.x = bounds.min.x; break;
            case 1: collisionPoint.position.x = bounds.max.x; break;
            case 2: collisionPoint.position.y = bounds.min.y; break;
            case 3: collisionPoint.position.y = bounds.max.y; break;
            case 4: collisionPoint.position.z = bounds.min.z; break;
            case 5: collisionPoint.position.z = bounds.max.z; break;
        }

        // Move the entire sphere out through the nearest face
        collisionPoint.penetration = sphere.radius + distances[closestFace];
    }

    return {true, {collisionPoint}};
}

CollisionResult collideOBBAndBounds(const OrientedBox& obb, const BoundingBox& bounds, float geometricTolerance) {
    if (obb.isInvalid() || bounds.isInvalid()) return {};

    // OBB local axes in world space.
    glm::mat3 rotation = glm::mat3_cast(glm::normalize(obb.orientation));
    glm::vec3 obbAxes[3] = {rotation[0], rotation[1], rotation[2]};
    glm::vec3 aabbAxes[3] = {glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, 0, 1)};
    glm::vec3 aabbCenter = (bounds.min + bounds.max) * 0.5f;
    glm::vec3 aabbHalfExtents = (bounds.max - bounds.min) * 0.5f;
    glm::vec3 centerDifference = obb.center - aabbCenter;

    // Build the 15 candidate SAT axes.
    glm::vec3 axes[15];

    int axisCount = 0;
    for (int i = 0; i < 3; i++) {
        axes[axisCount++] = obbAxes[i];
    }
    for (int i = 0; i < 3; i++) {
        axes[axisCount++] = aabbAxes[i];
    }
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            axes[axisCount++] = glm::cross(obbAxes[i], aabbAxes[j]);
        }
    }

    float smallestOverlap = FLT_MAX;
    glm::vec3 collisionNormal(0.0f);

    for (int i = 0; i < axisCount; i++) {
        float axisLengthSquared = glm::dot(axes[i], axes[i]);

        // Parallel edges produce a zero-length cross-product axis.
        if (axisLengthSquared < 1e-8f) {
            continue;
        }

        glm::vec3 axis = axes[i] / std::sqrt(axisLengthSquared);

        // Project both boxes onto the current axis.
        float radiusOBB = 0.0f;
        for (int j = 0; j < 3; j++) {
            radiusOBB += obb.halfExtents[j] * std::abs(glm::dot(obbAxes[j], axis));
        }

        float radiusAABB = 0.0f;
        for (int j = 0; j < 3; j++) {
            radiusAABB += aabbHalfExtents[j] * std::abs(glm::dot(aabbAxes[j], axis));
        }

        float distance = std::abs(glm::dot(centerDifference, axis));
        float overlap = radiusOBB + radiusAABB - distance;

        // A separating axis was found.
        if (overlap < -geometricTolerance) return {};

        if (overlap < smallestOverlap) {
            smallestOverlap = overlap;

            float direction = glm::dot(centerDifference, axis) >= 0.0f ? 1.0f : -1.0f;
            // Normal points from AABB (B) towards OBB (A).
            collisionNormal = axis * direction;
        }
    }

    // Calculate a representative contact point using support points.
    glm::vec3 pointA = getSupportPoint(obb, obbAxes, -collisionNormal);
    glm::vec3 pointB = getSupportPoint(bounds, collisionNormal);

    CollisionPoint contact{};
    contact.normal = collisionNormal;
    contact.position = (pointA + pointB) * 0.5f;
    contact.penetration = std::max(0.0f, smallestOverlap);

    return {true, {contact}};
}

CollisionResult collideSphereAndOBB(const BoundingSphere& sphere, const OrientedBox& obb, float geometricTolerance) {
    if (sphere.isInvalid() || obb.isInvalid()) return {};

    glm::mat3 rotationMatrix = glm::mat3_cast(glm::normalize(obb.orientation));
    glm::mat3 inverseRotation = glm::transpose(rotationMatrix);

    BoundingSphere localSphere = sphere;
    localSphere.center = inverseRotation * (sphere.center - obb.center);

    BoundingBox localBounds{-obb.halfExtents, obb.halfExtents};
    CollisionResult result = collideSphereAndBounds(localSphere, localBounds, geometricTolerance);

    if (!result.hit) return {};

    // Transform contact information back into world space.
    for (size_t i = 0; i < result.collisionPoints.size(); i++) {
        CollisionPoint& contact = result.collisionPoints[i];

        contact.position = obb.center + rotationMatrix * contact.position;
        contact.normal = rotationMatrix * contact.normal;
    }

    return result;
}

CollisionResult collideSphereAndSphere(
    const BoundingSphere& sphereA,
    const BoundingSphere& sphereB,
    float geometricTolerance
) {
    if (sphereA.isInvalid() || sphereB.isInvalid()) return {};

    glm::vec3 difference = sphereA.center - sphereB.center;

    float distanceSquared = glm::dot(difference, difference);
    float radiusSum = sphereA.radius + sphereB.radius;

    if (distanceSquared > (radiusSum + geometricTolerance) * (radiusSum + geometricTolerance)) {
        return {};
    }

    float distance = std::sqrt(distanceSquared);

    glm::vec3 normal(0.0f);
    if (distance > 1e-8f) {
        normal = difference / distance;
    } else {
        // Centers coincide -> fallback
        normal = glm::vec3(1.0f, 0.0f, 0.0f);
    }

    glm::vec3 pointA = sphereA.center - normal * sphereA.radius;
    glm::vec3 pointB = sphereB.center + normal * sphereB.radius;

    CollisionPoint contact;
    contact.position = (pointA + pointB) * 0.5f;
    contact.normal = normal;

    return {true, {contact}};
}

CollisionResult collideOBBAndOBB(const OrientedBox& obbA, const OrientedBox& obbB, float geometricTolerance) {
    if (obbA.isInvalid() || obbB.isInvalid()) return {};

    glm::mat3 rotationA = glm::mat3_cast(glm::normalize(obbA.orientation));
    glm::mat3 rotationB = glm::mat3_cast(glm::normalize(obbB.orientation));

    glm::vec3 axesA[3] = {rotationA[0], rotationA[1], rotationA[2]};
    glm::vec3 axesB[3] = {rotationB[0], rotationB[1], rotationB[2]};
    glm::vec3 centerDifference = obbA.center - obbB.center;

    glm::vec3 axes[15];
    int axisCount = 0;
    // Face normals of A.
    for (int i = 0; i < 3; i++) {
        axes[axisCount++] = axesA[i];
    }
    // Face normals of B.
    for (int i = 0; i < 3; i++) {
        axes[axisCount++] = axesB[i];
    }
    // Cross products of edge directions.
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            axes[axisCount++] = glm::cross(axesA[i], axesB[j]);
        }
    }

    float minimumOverlap = FLT_MAX;
    glm::vec3 minimumAxis(0.0f);

    for (int i = 0; i < axisCount; i++) {
        float axisLengthSquared = glm::dot(axes[i], axes[i]);

        // Parallel edges produce degenerate cross-product axes.
        if (axisLengthSquared < 1e-8f) continue;

        glm::vec3 axis = axes[i] / std::sqrt(axisLengthSquared);

        float radiusA = 0.0f;
        float radiusB = 0.0f;
        for (int j = 0; j < 3; j++) {
            radiusA += obbA.halfExtents[j] * std::abs(glm::dot(axesA[j], axis));
            radiusB += obbB.halfExtents[j] * std::abs(glm::dot(axesB[j], axis));
        }

        float distance = std::abs(glm::dot(centerDifference, axis));
        float overlap = radiusA + radiusB - distance;

        if (overlap < -geometricTolerance) return {};

        if (overlap < minimumOverlap) {
            minimumOverlap = overlap;
            // Normal points from B toward A.
            float direction = glm::dot(centerDifference, axis) >= 0.0f ? 1.0f : -1.0f;
            minimumAxis = axis * direction;
        }
    }

    // Generate approximate support points.
    glm::vec3 supportA = obbA.center;
    glm::vec3 supportB = obbB.center;

    for (int i = 0; i < 3; i++) {
        float signA = glm::dot(axesA[i], -minimumAxis) >= 0.0f ? 1.0f : -1.0f;
        float signB = glm::dot(axesB[i], minimumAxis) >= 0.0f ? 1.0f : -1.0f;

        supportA += axesA[i] * obbA.halfExtents[i] * signA;
        supportB += axesB[i] * obbB.halfExtents[i] * signB;
    }

    CollisionPoint contact;
    contact.position = (supportA + supportB) * 0.5f;
    contact.normal = minimumAxis;
    return {true, {contact}};
}

CollisionResult collideBoundsAndBounds(
    const BoundingBox& boundsA,
    const BoundingBox& boundsB,
    float geometricTolerance
) {
    if (boundsA.isInvalid() || boundsB.isInvalid()) return {};

    float overlaps[3] = {
        std::min(boundsA.max.x, boundsB.max.x) - std::max(boundsA.min.x, boundsB.min.x),
        std::min(boundsA.max.y, boundsB.max.y) - std::max(boundsA.min.y, boundsB.min.y),
        std::min(boundsA.max.z, boundsB.max.z) - std::max(boundsA.min.z, boundsB.min.z)
    };

    for (int i = 0; i < 3; i++) {
        if (overlaps[i] < -geometricTolerance) return {};
    }

    // Find the axis with the smallest overlap.
    int axis = 0;
    for (int i = 1; i < 3; i++) {
        if (overlaps[i] < overlaps[axis]) {
            axis = i;
        }
    }

    glm::vec3 centerA = (boundsA.min + boundsA.max) * 0.5f;
    glm::vec3 centerB = (boundsB.min + boundsB.max) * 0.5f;

    float centerDifference = centerA[axis] - centerB[axis];

    glm::vec3 normal(0.0f);
    normal[axis] = centerDifference >= 0.0f ? 1.0f : -1.0f;

    // Calculate a representative contact point.
    glm::vec3 position;
    for (int i = 0; i < 3; i++) {
        if (i == axis) {
            float surfaceA = centerDifference >= 0.0f ? boundsA.min[i] : boundsA.max[i];
            float surfaceB = centerDifference >= 0.0f ? boundsB.max[i] : boundsB.min[i];
            position[i] = (surfaceA + surfaceB) * 0.5f;
        } else {
            float overlapMin = std::max(boundsA.min[i], boundsB.min[i]);
            float overlapMax = std::min(boundsA.max[i], boundsB.max[i]);
            position[i] = (overlapMin + overlapMax) * 0.5f;
        }
    }

    CollisionPoint contact{};
    contact.position = position;
    contact.normal = normal;
    contact.penetration = std::max(0.0f, overlaps[axis]);
    return {true, {contact}};
}