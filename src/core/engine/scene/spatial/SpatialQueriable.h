#ifndef TOOMANYBLOCKS_SPATIALQUERIABLE_H
#define TOOMANYBLOCKS_SPATIALQUERIABLE_H

#include <functional>
#include <glm/glm.hpp>

#include "engine/geometry/BoundingVolume.h"

template <typename T>
class SpatialQueriable {
public:
    virtual void query(const BoundingBox& bounds, std::function<void(T)> callback) const = 0;

    virtual void querySegment(
        const glm::vec3& start,
        const glm::vec3& delta,
        std::function<float(T, float)> callback
    ) const = 0;
};

#endif
