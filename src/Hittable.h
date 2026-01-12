#pragma once

#include <glm/glm.hpp>
#include "Ray.h"
#include <memory>

class Material;  // Forward declaration

/**
 * @brief Bundles ray-object intersection data
 */
struct HitRecord {
    glm::vec3 point;
    glm::vec3 normal;
    float t;
    bool front_face;
    std::shared_ptr<Material> material;
    
    /**
     * @brief Set the surface normal, ensuring it always points against the ray
     * @param ray The incoming ray
     * @param outward_normal The geometric outward normal of the surface
     *
     * This function determines whether the ray hit the front or back face
     * of the surface, and sets the normal to always point against the ray direction.
     *
     * Uses dot product to determine face:
     * - If dot(ray.direction, outward_normal) < 0, ray is hitting front face
     * - front_face is true for front hits, false for back hits
     * - Normal always points opposite to ray direction for consistent shading
     */
    void set_face_normal(const Ray& ray, const glm::vec3& outward_normal) {
        // YOUR CODE HERE
        // Calculate if this is a front face hit
        // Set front_face boolean
        // Set normal to point against the ray
        front_face = glm::dot(ray.direction, outward_normal) < 0;
        normal = front_face ? outward_normal : -outward_normal;
    }
};

/**
 * @brief Abstract base class for all hittable objects
 * Provides uniform interface for ray-object intersection testing
 */
class Hittable {
public:
    virtual ~Hittable() = default;
    
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const = 0;
};
