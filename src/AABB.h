#pragma once

#include <glm/glm.hpp>
#include "Ray.h"
#include <algorithm>
#include <limits>

/**
 * @brief Axis-Aligned Bounding Box for spatial acceleration
 * 
 * An AABB is a box whose edges are parallel to the coordinate axes.
 * Used for BVH acceleration structure to quickly reject rays that
 * don't intersect a group of objects.
 */
class AABB {
public:
    glm::vec3 min_point;  // Minimum corner of the box
    glm::vec3 max_point;  // Maximum corner of the box

    AABB() 
        : min_point(std::numeric_limits<float>::max())
        , max_point(-std::numeric_limits<float>::max()) {}

    AABB(const glm::vec3& min_pt, const glm::vec3& max_pt)
        : min_point(min_pt), max_point(max_pt) {}

    /**
     * @brief Test if a ray intersects this bounding box
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @return true if the ray intersects the box within [t_min, t_max]
     * 
     * Uses the slab method - optimized version that avoids branches
     * This is the key optimization that makes BVH fast
     */
    bool hit(const Ray& ray, float t_min, float t_max) const {
        // For each axis (x, y, z), compute the intersection t values
        for (int axis = 0; axis < 3; axis++) {
            float inv_d = 1.0f / ray.direction[axis];
            float t0 = (min_point[axis] - ray.origin[axis]) * inv_d;
            float t1 = (max_point[axis] - ray.origin[axis]) * inv_d;
            
            // Handle negative direction (swap t0 and t1)
            if (inv_d < 0.0f) {
                std::swap(t0, t1);
            }
            
            // Update the valid interval
            t_min = t0 > t_min ? t0 : t_min;
            t_max = t1 < t_max ? t1 : t_max;
            
            // Early exit if interval becomes invalid
            if (t_max <= t_min) {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief Check if this AABB is valid (has non-zero volume)
     */
    bool is_valid() const {
        return min_point.x <= max_point.x &&
               min_point.y <= max_point.y &&
               min_point.z <= max_point.z;
    }

    /**
     * @brief Expand this AABB to include a point
     */
    void expand(const glm::vec3& point) {
        min_point = glm::min(min_point, point);
        max_point = glm::max(max_point, point);
    }

    /**
     * @brief Expand this AABB to include another AABB
     */
    void expand(const AABB& other) {
        min_point = glm::min(min_point, other.min_point);
        max_point = glm::max(max_point, other.max_point);
    }

    /**
     * @brief Get the center of the bounding box
     */
    glm::vec3 center() const {
        return (min_point + max_point) * 0.5f;
    }

    /**
     * @brief Get the size (extent) along each axis
     */
    glm::vec3 size() const {
        return max_point - min_point;
    }

    /**
     * @brief Get the surface area of the bounding box (for SAH)
     */
    float surface_area() const {
        glm::vec3 d = size();
        return 2.0f * (d.x * d.y + d.y * d.z + d.z * d.x);
    }

    /**
     * @brief Get the longest axis (0=x, 1=y, 2=z)
     */
    int longest_axis() const {
        glm::vec3 d = size();
        if (d.x > d.y && d.x > d.z) return 0;
        if (d.y > d.z) return 1;
        return 2;
    }

    /**
     * @brief Pad the AABB to avoid degenerate boxes
     * Adds a small epsilon to thin boxes
     */
    AABB padded() const {
        const float delta = 0.0001f;
        glm::vec3 new_min = min_point;
        glm::vec3 new_max = max_point;
        
        for (int i = 0; i < 3; i++) {
            if (new_max[i] - new_min[i] < delta) {
                new_min[i] -= delta;
                new_max[i] += delta;
            }
        }
        return AABB(new_min, new_max);
    }
};

/**
 * @brief Create an AABB that surrounds two AABBs
 */
inline AABB surrounding_box(const AABB& box0, const AABB& box1) {
    return AABB(
        glm::min(box0.min_point, box1.min_point),
        glm::max(box0.max_point, box1.max_point)
    );
}
