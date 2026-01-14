#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>

/**
 * @brief Infinite plane primitive defined by point and normal
 */
class Plane : public Hittable {
private:
    glm::vec3 point;
    glm::vec3 normal;
    std::shared_ptr<Material> material;
    
public:
    /**
     * @brief Construct a plane
     * @param point Any point that lies on the plane
     * @param normal The normal vector (will be normalized internally)
     * @param material The material for this plane
     */
    Plane(const glm::vec3& point, const glm::vec3& normal, std::shared_ptr<Material> material)
        : point(point), normal(glm::normalize(normal)), material(material) {
        // Constructor body (already complete above in initializer list)
    }
    
    /**
     * @brief Test ray-plane intersection
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @param record Output hit record
     * @return true if intersection found
     *
     * Solves for intersection using plane equation: (P - point) · normal = 0
     * Returns false if ray is parallel to plane or intersection is out of range.
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        // YOUR CODE HERE
        
        // Step 1: Calculate denominator
        float denominator = glm::dot(ray.direction, normal);
        // Step 2: Check for parallel ray
        if (std::abs(denominator) < 1e-8) {
            return false; // Ray is parallel to plane
        }
        
        // Step 3: Calculate numerator
        float numerator = glm::dot(ray.origin - point, normal);
        
        // Step 4: Calculate t
        float t = -numerator / denominator;

        // Step 5: Check valid range
        if (t < t_min || t > t_max) {
            return false; // Intersection outside valid range
        }

        // Step 6: Fill HitRecord
        record.t = t;
        record.point = ray.at(t);
        record.set_face_normal(ray, normal);
        record.material = this->material;
        
        // Step 7: Return true
        return true;
    }
    
    /**
     * @brief Infinite planes don't have finite bounding boxes
     * This means planes cannot be efficiently placed in a BVH.
     * In practice, use finite rectangles or clip planes at scene bounds.
     */
    virtual bool bounding_box(AABB& output_box) const override {
        // Infinite planes don't have finite bounding boxes
        // Return false to indicate no valid bounding box
        return false;
    }
    
    glm::vec3 get_point() const { return point; }
    glm::vec3 get_normal() const { return normal; }
};

/**
 * ===================================================================================
 * PLANE INTERSECTION - GEOMETRIC INTUITION
 * ===================================================================================
 * 
 * Think of a plane as an infinite flat surface. When does a ray hit it?
 * 
 * 1. The ray must not be parallel to the plane
 *    - direction · normal ≠ 0
 *    - If they're perpendicular, the ray is parallel to the plane
 * 
 * 2. The intersection point must be in front of the ray
 *    - t > 0 (or t > t_min for numerical stability)
 * 
 * 3. Visual understanding:
 *    - normal points "up" from the plane
 *    - If ray.direction · normal < 0, ray is hitting the front face
 *    - If ray.direction · normal > 0, ray is hitting the back face
 * 
 * COMMON USES IN RAY TRACING:
 * - Ground plane (horizontal plane below scene)
 * - Walls and floors in architectural rendering
 * - Clipping planes
 * - Simplified mirrors
 * 
 * OPTIMIZATIONS:
 * - Store d = normal · point to avoid recalculating
 * - Precompute 1/denominator if testing many rays against same plane
 * 
 * ===================================================================================
 * TESTING IDEAS
 * ===================================================================================
 * 
 * 1. Create a ground plane:
 *    Plane(vec3(0, -1, 0), vec3(0, 1, 0), green_material)
 *    This creates a horizontal plane at y = -1
 * 
 * 2. Create a back wall:
 *    Plane(vec3(0, 0, -5), vec3(0, 0, 1), white_material)
 *    This creates a vertical plane at z = -5
 * 
 * 3. Test edge cases:
 *    - Ray origin on the plane
 *    - Ray parallel to plane
 *    - Ray perpendicular to plane
 *    - Grazing angles
 * 
 * ===================================================================================
 */
