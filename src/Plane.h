#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>

/**
 * @brief Infinite Plane primitive
 * 
 * A plane is defined by:
 * - A point on the plane
 * - A normal vector perpendicular to the plane
 * 
 * Mathematical representation:
 * All points P on the plane satisfy: (P - P₀) · N = 0
 * Where P₀ is a point on the plane and N is the normal
 * 
 * Equivalent form: N · P = d, where d = N · P₀
 * 
 * LEARNING OBJECTIVES:
 * - Implement ray-plane intersection
 * - Understand dot product applications in geometry
 * - Learn about parametric ray equations
 * - Practice inheritance and virtual function implementation
 */
class Plane : public Hittable {
private:
    glm::vec3 point;                      // A point on the plane
    glm::vec3 normal;                     // Normal vector (should be normalized)
    std::shared_ptr<Material> material;   // Material properties
    
public:
    /**
     * @brief Construct a plane
     * @param point Any point that lies on the plane
     * @param normal The normal vector (will be normalized internally)
     * @param material The material for this plane
     * 
     * TODO: Implement constructor
     * 
     * TASK:
     * 1. Store the point
     * 2. Normalize the normal vector and store it
     * 3. Store the material
     * 
     * HINT:
     * Use glm::normalize() to ensure normal is a unit vector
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
     * TODO: Implement this function!
     * 
     * RAY-PLANE INTERSECTION DERIVATION:
     * ===================================
     * 
     * Ray equation: P(t) = origin + t * direction
     * Plane equation: (P - point) · normal = 0
     * 
     * Substitute ray into plane equation:
     * (origin + t * direction - point) · normal = 0
     * 
     * Expand:
     * (origin - point) · normal + t * (direction · normal) = 0
     * 
     * Solve for t:
     * t = -((origin - point) · normal) / (direction · normal)
     * 
     * Let's define:
     * - denominator = direction · normal
     * - numerator = (origin - point) · normal
     * 
     * Then: t = -numerator / denominator
     * 
     * SPECIAL CASES:
     * 1. If denominator ≈ 0: Ray is parallel to plane (no intersection or infinite intersections)
     * 2. If t < t_min or t > t_max: Intersection outside valid range
     * 3. If numerator = 0: Ray origin is on the plane
     * 
     * IMPLEMENTATION STEPS:
     * 1. Calculate denominator = dot(ray.direction, normal)
     * 2. Check if abs(denominator) < epsilon (parallel case) → return false
     * 3. Calculate numerator = dot(ray.origin - point, normal)
     * 4. Calculate t = -numerator / denominator
     * 5. Check if t is in valid range [t_min, t_max] → return false if not
     * 6. Fill in HitRecord:
     *    - record.t = t
     *    - record.point = ray.at(t)
     *    - record.set_face_normal(ray, normal)
     *    - record.material = this->material
     * 7. Return true
     * 
     * HINTS:
     * - Use glm::dot() for dot products
     * - Use a small epsilon like 1e-8 to check for parallel rays
     * - Remember to use set_face_normal() to handle front/back faces correctly
     * 
     * DEBUGGING TIPS:
     * - Test with a horizontal plane (normal = (0, 1, 0), point = (0, 0, 0))
     * - Test with rays perpendicular to the plane
     * - Test with rays parallel to the plane
     * - Print out t values to ensure they're reasonable
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        // YOUR CODE HERE
        
        // Step 1: Calculate denominator
        
        // Step 2: Check for parallel ray
        
        // Step 3: Calculate numerator
        
        // Step 4: Calculate t
        
        // Step 5: Check valid range
        
        // Step 6: Fill HitRecord
        
        // Step 7: Return true
        
        return false; // Replace this
    }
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
