#include "Sweep.h"

static void moveContacts(std::vector<CollisionPoint>& contacts, const glm::vec3& delta) {
    for (size_t i = 0; i < contacts.size(); i++) {
        contacts[i].position += delta;
    }
}

static bool sweepSAT(
    const glm::vec3& centerDifference,
    const glm::vec3& relativeVelocity,
    const glm::vec3* axes,
    const float* radiusSums,
    int axisCount,
    float maxTime,
    float geometricTolerance,
    float& outTime
) {
    float tEnter = 0.0f;
    float tExit = maxTime;

    bool foundEnteringAxis = false;

    for (int i = 0; i < axisCount; i++) {
        float axisLengthSquared = glm::dot(axes[i], axes[i]);

        // Ignore degenerate axes, such as parallel-edge cross products.
        if (axisLengthSquared < 1e-8f) continue;

        float axisLength = std::sqrt(axisLengthSquared);
        glm::vec3 axis = axes[i] / axisLength;

        float radius = radiusSums[i] / axisLength + geometricTolerance;
        float distance = glm::dot(centerDifference, axis);
        float speed = glm::dot(relativeVelocity, axis);

        if (std::abs(speed) < 1e-8f) {
            if (std::abs(distance) > radius) {
                return false;
            }
            continue;
        }

        float t1 = (-radius - distance) / speed;
        float t2 = (radius - distance) / speed;
        if (t1 > t2) {
            std::swap(t1, t2);
        }

        if (t1 > tEnter) {
            tEnter = t1;
            foundEnteringAxis = true;
        }

        tExit = std::min(tExit, t2);
        if (tEnter > tExit) {
            return false;
        }
    }

    if (tExit < 0.0f || tEnter > maxTime) {
        return false;
    }

    outTime = std::max(0.0f, std::min(tEnter, maxTime));

    // If no entering axis was found, there was no future impact.
    // Initial overlap should already have been handled separately.
    return foundEnteringAxis;
}

SweepResult sweepPointAndBounds(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const BoundingBox& bounds,
    const glm::vec3& boundsVelocity,
    float maxTime,
    float geometricTolerance
) {
    if (bounds.isInvalid() || maxTime < 0.0f) return {};

    CollisionResult initial = collidePointAndBounds(point, bounds, geometricTolerance);
    if (initial.hit) {
        return {true, 0.0f, std::move(initial.collisionPoints)};
    }

    glm::vec3 relativeVelocity = pointVelocity - boundsVelocity;
    BoundingBox expandedBounds = bounds.extendedBy(geometricTolerance);

    float tEnter = 0.0f;
    float tExit = maxTime;

    int enteringAxis = -1;

    for (int axis = 0; axis < 3; axis++) {
        float position = point[axis];
        float velocity = relativeVelocity[axis];

        float min = expandedBounds.min[axis];
        float max = expandedBounds.max[axis];

        if (std::abs(velocity) < 1e-8f) {
            if (position < min || position > max) {
                return {};
            }
            continue;
        }

        float t1 = (min - position) / velocity;
        float t2 = (max - position) / velocity;
        if (t1 > t2) {
            std::swap(t1, t2);
        }

        if (t1 > tEnter) {
            tEnter = t1;
            enteringAxis = axis;
        }

        tExit = std::min(tExit, t2);

        if (tEnter > tExit) {
            return {};
        }
    }

    if (enteringAxis < 0 || tExit < 0.0f || tEnter > maxTime) {
        return {};
    }

    float time = std::max(0.0f, std::min(tEnter, maxTime));

    // The contact is built from the entering axis
    bool movingPositive = relativeVelocity[enteringAxis] > 0.0f;

    CollisionPoint contact{};
    contact.normal[enteringAxis] = movingPositive ? -1.0f : 1.0f;

    glm::vec3 relativePoint = point + relativeVelocity * time;
    contact.position = glm::clamp(relativePoint, bounds.min, bounds.max);
    contact.position[enteringAxis] = movingPositive ? bounds.min[enteringAxis] : bounds.max[enteringAxis];
    contact.position += boundsVelocity * time;

    return {true, time, {contact}};
}

SweepResult sweepPointAndSphere(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const BoundingSphere& sphere,
    const glm::vec3& sphereVelocity,
    float maxTime,
    float geometricTolerance
) {
    if (sphere.isInvalid() || maxTime < 0.0f) return {};

    float radius = sphere.radius + geometricTolerance;

    glm::vec3 relativePosition = point - sphere.center;
    glm::vec3 relativeVelocity = pointVelocity - sphereVelocity;

    float c = glm::dot(relativePosition, relativePosition) - radius * radius;
    if (c <= 0.0f) {
        float distance = glm::length(relativePosition);
        glm::vec3 normal = distance > 1e-8f ? relativePosition / distance : glm::vec3(1.0f, 0.0f, 0.0f);

        CollisionPoint contact{};
        contact.normal = normal;
        contact.position = sphere.center + normal * sphere.radius;
        contact.penetration = std::max(0.0f, sphere.radius - distance);
        return {true, 0.0f, {contact}};
    }

    // Solve |relativePosition + relativeVelocity * t|^2 = radius^2
    float a = glm::dot(relativeVelocity, relativeVelocity);
    if (a < 1e-12f) return {};

    float b = glm::dot(relativePosition, relativeVelocity);

    bool movingAway = b >= 0.0f;
    if (movingAway) return {};

    float discriminant = b * b - a * c;
    if (discriminant < 0.0f) return {};

    float time = (-b - std::sqrt(discriminant)) / a;
    if (time < 0.0f || time > maxTime) return {};

    glm::vec3 relativeAtImpact = relativePosition + relativeVelocity * time;
    float distance = glm::length(relativeAtImpact);
    glm::vec3 normal = distance > 1e-8f ? relativeAtImpact / distance : -glm::normalize(relativeVelocity);

    CollisionPoint contact{};
    contact.normal = normal;
    contact.position = sphere.center + sphereVelocity * time + normal * sphere.radius;
    contact.penetration = 0.0f;

    return {true, time, {contact}};
}

SweepResult sweepPointAndOBB(
    const glm::vec3& point,
    const glm::vec3& pointVelocity,
    const OrientedBox& obb,
    const glm::vec3& obbVelocity,
    float maxTime,
    float geometricTolerance
) {
    if (obb.isInvalid() || maxTime < 0.0f) return {};

    glm::mat3 rotation = glm::mat3_cast(glm::normalize(obb.orientation));
    glm::mat3 inverseRotation = glm::transpose(rotation);

    BoundingBox localBounds{-obb.halfExtents, obb.halfExtents};
    glm::vec3 localPoint = inverseRotation * (point - obb.center);
    glm::vec3 localVelocity = inverseRotation * (pointVelocity - obbVelocity);

    SweepResult result = sweepPointAndBounds(
        localPoint, localVelocity, localBounds, glm::vec3(0.0f), maxTime, geometricTolerance
    );
    if (!result.hit) return {};

    glm::vec3 worldOffset = obb.center + obbVelocity * result.timeOfImpact;
    for (CollisionPoint& contact : result.collisionPoints) {
        contact.position = rotation * contact.position + worldOffset;
        contact.normal = rotation * contact.normal;
    }

    return result;
}

SweepResult sweepSphereAndBounds(
    const BoundingSphere& sphere,
    const glm::vec3& sphereVelocity,
    const BoundingBox& bounds,
    const glm::vec3& boundsVelocity,
    float maxTime,
    float geometricTolerance
) {
    if (sphere.isInvalid() || bounds.isInvalid() || maxTime < 0.0f) return {};

    CollisionResult initial = collideSphereAndBounds(sphere, bounds, geometricTolerance);
    if (initial.hit) {
        return {true, 0.0f, std::move(initial.collisionPoints)};
    }

    glm::vec3 relativeVelocity = sphereVelocity - boundsVelocity;
    float speed = glm::length(relativeVelocity);
    if (speed < 1e-8f) {
        return {};
    }

    // Conservative advancement
    const int maxIterations = 64;

    float time = 0.0f;
    for (int iteration = 0; iteration < maxIterations; iteration++) {
        glm::vec3 center = sphere.center + relativeVelocity * time;

        glm::vec3 closestPoint = glm::clamp(center, bounds.min, bounds.max);

        glm::vec3 difference = center - closestPoint;
        float distance = glm::length(difference);

        float gap = distance - sphere.radius - geometricTolerance;

        if (gap <= 0.0f) {
            BoundingSphere movedSphere = sphere;
            movedSphere.center = center;

            CollisionResult collision = collideSphereAndBounds(movedSphere, bounds, geometricTolerance);
            if (!collision.hit) {
                return {};
            }

            moveContacts(collision.collisionPoints, boundsVelocity * time);
            return {true, time, std::move(collision.collisionPoints)};
        }

        // No collision can occur within the remaining interval
        if (time >= maxTime) return {};

        float step = gap / speed;
        if (step <= 0.0f || time + step == time) {
            return {};
        }

        float nextTime = time + step;
        time = nextTime > maxTime ? maxTime : nextTime;
    }

    // Recheck when reaching max time
    if (time >= maxTime) {
        glm::vec3 center = sphere.center + relativeVelocity * time;
        glm::vec3 closestPoint = glm::clamp(center, bounds.min, bounds.max);

        float distance = glm::length(center - closestPoint);
        float gap = distance - sphere.radius - geometricTolerance;

        if (gap <= 0.0f) {
            BoundingSphere movedSphere = sphere;
            movedSphere.center = center;

            CollisionResult collision = collideSphereAndBounds(movedSphere, bounds, geometricTolerance);
            if (collision.hit) {
                moveContacts(collision.collisionPoints, boundsVelocity * time);
                return {true, time, std::move(collision.collisionPoints)};
            }
        }
    }

    // Could not converge within the iteration limit
    return {};
}

SweepResult sweepOBBAndBounds(
    const OrientedBox& box,
    const glm::vec3& boxVelocity,
    const BoundingBox& bounds,
    const glm::vec3& boundsVelocity,
    float maxTime,
    float geometricTolerance
) {
    if (bounds.isInvalid() || maxTime < 0.0f) return {};

    CollisionResult initial = collideOBBAndBounds(box, bounds, geometricTolerance);
    if (initial.hit) {
        return {true, 0.0f, initial.collisionPoints};
    }

    glm::mat3 rotation = glm::mat3_cast(glm::normalize(box.orientation));
    glm::vec3 obbAxes[3] = {rotation[0], rotation[1], rotation[2]};
    glm::vec3 aabbAxes[3] = {glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, 0, 1)};
    glm::vec3 aabbCenter = (bounds.min + bounds.max) * 0.5f;
    glm::vec3 aabbHalfExtents = (bounds.max - bounds.min) * 0.5f;

    glm::vec3 axes[15];
    float radiusSums[15];

    int axisCount = 0;

    // Three OBB face normals.
    for (int i = 0; i < 3; i++) {
        axes[axisCount] = obbAxes[i];

        float radiusOBB = box.halfExtents[i];
        float radiusAABB = 0.0f;

        for (int j = 0; j < 3; j++) {
            radiusAABB += aabbHalfExtents[j] * std::abs(glm::dot(aabbAxes[j], axes[axisCount]));
        }

        radiusSums[axisCount++] = radiusOBB + radiusAABB;
    }

    // Three AABB face normals.
    for (int i = 0; i < 3; i++) {
        axes[axisCount] = aabbAxes[i];

        float radiusOBB = 0.0f;
        for (int j = 0; j < 3; j++) {
            radiusOBB += box.halfExtents[j] * std::abs(glm::dot(obbAxes[j], axes[axisCount]));
        }

        float radiusAABB = aabbHalfExtents[i];
        radiusSums[axisCount++] = radiusOBB + radiusAABB;
    }

    // Nine cross products of edge directions.
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            axes[axisCount] = glm::cross(obbAxes[i], aabbAxes[j]);

            float radiusOBB = 0.0f;
            float radiusAABB = 0.0f;
            for (int k = 0; k < 3; k++) {
                radiusOBB += box.halfExtents[k] * std::abs(glm::dot(obbAxes[k], axes[axisCount]));
                radiusAABB += aabbHalfExtents[k] * std::abs(glm::dot(aabbAxes[k], axes[axisCount]));
            }

            radiusSums[axisCount++] = radiusOBB + radiusAABB;
        }
    }

    glm::vec3 relativeVelocity = boxVelocity - boundsVelocity;
    glm::vec3 centerDifference = box.center - aabbCenter;

    float time;
    if (!sweepSAT(centerDifference, relativeVelocity, axes, radiusSums, axisCount, maxTime, geometricTolerance, time)) {
        return {};
    }

    // Reconstruct the shapes at the impact time.
    OrientedBox movedBox = box;
    movedBox.center += boxVelocity * time;

    BoundingBox movedBounds = bounds.movedBy(boundsVelocity * time);
    CollisionResult collision = collideOBBAndBounds(movedBox, movedBounds, geometricTolerance);
    if (!collision.hit) {
        return {};
    }

    return {true, time, collision.collisionPoints};
}

SweepResult sweepBoundsAndBounds(
    const BoundingBox& boundsA,
    const glm::vec3& velocityA,
    const BoundingBox& boundsB,
    const glm::vec3& velocityB,
    float maxTime,
    float geometricTolerance
) {
    if (boundsA.isInvalid() || boundsB.isInvalid() || maxTime < 0.0f) return {};

    // Check whether the bounds are already colliding.
    CollisionResult initialCollision = collideBoundsAndBounds(boundsA, boundsB, geometricTolerance);

    if (initialCollision.hit) {
        return {true, 0.0f, std::move(initialCollision.collisionPoints)};
    }

    // Work in the relative-motion frame.
    glm::vec3 relativeVelocity = velocityA - velocityB;

    glm::vec3 centerA = (boundsA.min + boundsA.max) * 0.5f;
    glm::vec3 centerB = (boundsB.min + boundsB.max) * 0.5f;

    glm::vec3 halfExtentsA = (boundsA.max - boundsA.min) * 0.5f;
    glm::vec3 halfExtentsB = (boundsB.max - boundsB.min) * 0.5f;

    glm::vec3 centerDifference = centerA - centerB;
    glm::vec3 radiusSums = halfExtentsA + halfExtentsB;

    float tEnter = 0.0f;
    float tExit = maxTime;

    bool foundEnteringAxis = false;

    for (int axis = 0; axis < 3; axis++) {
        float distance = centerDifference[axis];
        float velocity = relativeVelocity[axis];

        float radius = radiusSums[axis] + geometricTolerance;

        // No relative movement along this axis.
        if (std::abs(velocity) < 1e-8f) {
            if (std::abs(distance) > radius) {
                return {};
            }
            continue;
        }

        // Calculate the time interval during which the
        // projections overlap on this axis.
        float t1 = (-radius - distance) / velocity;
        float t2 = (radius - distance) / velocity;
        if (t1 > t2) {
            std::swap(t1, t2);
        }

        if (t1 > tEnter) {
            tEnter = t1;
            foundEnteringAxis = true;
        }

        tExit = std::min(tExit, t2);

        if (tEnter > tExit) {
            return {};
        }
    }

    // No collision within the requested interval.
    if (tExit < 0.0f || tEnter > maxTime || !foundEnteringAxis) {
        return {};
    }

    float time = std::max(0.0f, std::min(tEnter, maxTime));

    // Reconstruct both bounds at the impact time.
    BoundingBox boundsAAtImpact = boundsA.movedBy(velocityA * time);
    BoundingBox boundsBAtImpact = boundsB.movedBy(velocityB * time);

    CollisionResult impactCollision = collideBoundsAndBounds(boundsAAtImpact, boundsBAtImpact, geometricTolerance);
    if (!impactCollision.hit) {
        return {};
    }

    return {true, time, std::move(impactCollision.collisionPoints)};
}

SweepResult sweepSphereAndOBB(
    const BoundingSphere& sphere,
    const glm::vec3& sphereVelocity,
    const OrientedBox& obb,
    const glm::vec3& obbVelocity,
    float maxTime,
    float geometricTolerance
) {
    if (sphere.isInvalid() || obb.isInvalid() || maxTime < 0.0f) return {};

    // Check for an existing collision.
    CollisionResult initialCollision = collideSphereAndOBB(sphere, obb, geometricTolerance);
    if (initialCollision.hit) {
        return {true, 0.0f, std::move(initialCollision.collisionPoints)};
    }

    glm::vec3 relativeVelocity = sphereVelocity - obbVelocity;

    if (glm::dot(relativeVelocity, relativeVelocity) < 1e-16f) return {};

    // Transform into the OBB's local coordinate space.
    glm::quat orientation = glm::normalize(obb.orientation);
    glm::mat3 rotation = glm::mat3_cast(orientation);
    glm::mat3 inverseRotation = glm::transpose(rotation);

    glm::vec3 localHalfExtents = obb.halfExtents;

    BoundingBox localBounds{-localHalfExtents, localHalfExtents};

    glm::vec3 localStart = inverseRotation * (sphere.center - obb.center);
    glm::vec3 localVelocity = inverseRotation * relativeVelocity;

    float time = 0.0f;

    float targetDistance = sphere.radius + geometricTolerance;

    const int maxIterations = 64;
    float distanceEpsilon = 1e-6f;
    float timeEpsilon = 1e-6f;

    for (int i = 0; i < maxIterations; i++) {
        glm::vec3 localCenter = localStart + localVelocity * time;
        glm::vec3 closestPoint = glm::clamp(localCenter, localBounds.min, localBounds.max);
        glm::vec3 difference = localCenter - closestPoint;

        float distance = glm::length(difference);

        // The sphere has reached the OBB.
        if (distance <= targetDistance + distanceEpsilon) {
            BoundingSphere sphereAtImpact = sphere;
            sphereAtImpact.center += relativeVelocity * time;

            CollisionResult impactCollision = collideSphereAndOBB(sphereAtImpact, obb, geometricTolerance);

            if (!impactCollision.hit) return {};

            // Convert contacts from the relative frame back to world space.
            glm::vec3 worldOffset = obbVelocity * time;

            for (size_t i = 0; i < impactCollision.collisionPoints.size(); i++) {
                impactCollision.collisionPoints[i].position += worldOffset;
            }

            return {true, time, std::move(impactCollision.collisionPoints)};
        }

        // Closest-point direction from the OBB toward the sphere.
        glm::vec3 normal = difference / distance;

        // Positive closing speed means the distance is decreasing.
        float closingSpeed = -glm::dot(localVelocity, normal);

        if (closingSpeed <= 1e-8f) return {};

        float distanceToTravel = distance - targetDistance;

        float deltaTime = distanceToTravel / closingSpeed;
        time += std::max(deltaTime, timeEpsilon);

        if (time > maxTime) return {};
    }

    // Check the endpoint in case advancement converged to maxTime.
    BoundingSphere sphereAtEnd = sphere;
    sphereAtEnd.center += relativeVelocity * maxTime;

    CollisionResult endCollision = collideSphereAndOBB(sphereAtEnd, obb, geometricTolerance);
    if (endCollision.hit) {
        glm::vec3 worldOffset = obbVelocity * maxTime;
        for (size_t i = 0; i < endCollision.collisionPoints.size(); ++i) {
            endCollision.collisionPoints[i].position += worldOffset;
        }
        return {true, maxTime, std::move(endCollision.collisionPoints)};
    }

    // Could not converge within the iteration limit
    return {};
}

SweepResult sweepSphereAndSphere(
    const BoundingSphere& sphereA,
    const glm::vec3& velocityA,
    const BoundingSphere& sphereB,
    const glm::vec3& velocityB,
    float maxTime,
    float geometricTolerance
) {
    if (sphereA.isInvalid() || sphereB.isInvalid() || maxTime < 0.0f) return {};

    // Check whether the spheres are already colliding.
    CollisionResult initialCollision = collideSphereAndSphere(sphereA, sphereB, geometricTolerance);
    if (initialCollision.hit) {
        return {true, 0.0f, std::move(initialCollision.collisionPoints)};
    }

    // Work in the relative-motion frame
    glm::vec3 relativePosition = sphereA.center - sphereB.center;
    glm::vec3 relativeVelocity = velocityA - velocityB;
    float combinedRadius = sphereA.radius + sphereB.radius + geometricTolerance;

    // Solve:
    // |relativePosition + relativeVelocity * t|^2
    //     = combinedRadius^2

    float a = glm::dot(relativeVelocity, relativeVelocity);
    float b = 2.0f * glm::dot(relativePosition, relativeVelocity);
    float c = glm::dot(relativePosition, relativePosition) - combinedRadius * combinedRadius;

    // No relative movement.
    if (a < 1e-12f) return {};

    float discriminant = b * b - 4.0f * a * c;

    if (discriminant < 0.0f) return {};

    float sqrtDiscriminant = std::sqrt(discriminant);
    float inverseDenominator = 0.5f / a;

    float t1 = (-b - sqrtDiscriminant) * inverseDenominator;
    float t2 = (-b + sqrtDiscriminant) * inverseDenominator;

    // We need the first non-negative time of impact.
    float time = (t1 >= 0.0f) ? t1 : t2;

    if (time < 0.0f || time > maxTime) return {};

    // Reconstruct both spheres at the impact time.
    BoundingSphere sphereAAtImpact = sphereA;
    BoundingSphere sphereBAtImpact = sphereB;

    sphereAAtImpact.center += velocityA * time;
    sphereBAtImpact.center += velocityB * time;

    CollisionResult impactCollision = collideSphereAndSphere(sphereAAtImpact, sphereBAtImpact, geometricTolerance);
    if (impactCollision.hit) {
        return {true, time, std::move(impactCollision.collisionPoints)};
    }
    return {};
}

SweepResult sweepOBBAndOBB(
    const OrientedBox& obbA,
    const glm::vec3& velocityA,
    const OrientedBox& obbB,
    const glm::vec3& velocityB,
    float maxTime,
    float geometricTolerance
) {
    if (maxTime < 0.0f) return {};

    // Check whether the boxes are already colliding.
    CollisionResult initialCollision = collideOBBAndOBB(obbA, obbB, geometricTolerance);
    if (initialCollision.hit) {
        return {true, 0.0f, std::move(initialCollision.collisionPoints)};
    }

    // Relative velocity: move A relative to stationary B.
    glm::vec3 relativeVelocity = velocityA - velocityB;

    // Build the world-space axes of both boxes.
    glm::quat orientationA = glm::normalize(obbA.orientation);
    glm::quat orientationB = glm::normalize(obbB.orientation);
    glm::mat3 rotationA = glm::mat3_cast(orientationA);
    glm::mat3 rotationB = glm::mat3_cast(orientationB);

    glm::vec3 axesA[3] = {rotationA[0], rotationA[1], rotationA[2]};
    glm::vec3 axesB[3] = {rotationB[0], rotationB[1], rotationB[2]};

    glm::vec3 halfA = obbA.halfExtents;
    glm::vec3 halfB = obbB.halfExtents;

    glm::vec3 centerDifference = obbA.center - obbB.center;

    // Build the 15 SAT candidate axes.
    glm::vec3 axes[15];

    int axisCount = 0;
    for (int i = 0; i < 3; i++) axes[axisCount++] = axesA[i];
    for (int i = 0; i < 3; i++) axes[axisCount++] = axesB[i];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            axes[axisCount++] = glm::cross(axesA[i], axesB[j]);
        }
    }

    float entryTime = 0.0f;
    float exitTime = maxTime;
    for (int i = 0; i < axisCount; i++) {
        const float axisLengthSquared = glm::dot(axes[i], axes[i]);

        // Parallel axes do not provide a useful separating test.
        if (axisLengthSquared < 1e-10f) continue;

        float axisLength = std::sqrt(axisLengthSquared);

        glm::vec3 axis = axes[i] / axisLength;

        // Projection radius of OBB A.
        float radiusA = std::abs(glm::dot(axis, axesA[0])) * halfA.x + std::abs(glm::dot(axis, axesA[1])) * halfA.y +
                        std::abs(glm::dot(axis, axesA[2])) * halfA.z;

        // Projection radius of OBB B.
        float radiusB = std::abs(glm::dot(axis, axesB[0])) * halfB.x + std::abs(glm::dot(axis, axesB[1])) * halfB.y +
                        std::abs(glm::dot(axis, axesB[2])) * halfB.z;

        // Divide the tolerance by the original axis length
        // before normalization, so the tolerance remains spatial.
        float radius = radiusA + radiusB + geometricTolerance;

        float distance = glm::dot(centerDifference, axis);
        float velocity = glm::dot(relativeVelocity, axis);

        // No relative movement along this axis.
        if (std::abs(velocity) < 1e-8f) {
            if (std::abs(distance) > radius) return {};
            continue;
        }

        // Calculate the time interval during which the
        // projections overlap on this axis.
        float t1 = (-radius - distance) / velocity;
        float t2 = (radius - distance) / velocity;

        if (t1 > t2) std::swap(t1, t2);

        entryTime = std::max(entryTime, t1);
        exitTime = std::min(exitTime, t2);

        if (entryTime > exitTime) return {};
    }

    // No collision within the requested interval.
    if (entryTime < 0.0f || entryTime > maxTime) return {};

    // Reconstruct both boxes at the impact time.
    OrientedBox obbAAtImpact = obbA;
    OrientedBox obbBAtImpact = obbB;

    obbAAtImpact.center += velocityA * entryTime;
    obbBAtImpact.center += velocityB * entryTime;

    CollisionResult impactCollision = collideOBBAndOBB(obbAAtImpact, obbBAtImpact, geometricTolerance);
    if (impactCollision.hit) {
        return {true, entryTime, impactCollision.collisionPoints};
    }
    return {};
}