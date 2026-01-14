#pragma once

#include <glm/glm.hpp>
#include "Ray.h"
#include "AABB.h"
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
    
    /**
     * @brief Test if a ray hits this object
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @param record Output hit record
     * @return true if intersection found
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const = 0;
    
    /**
     * @brief Get the axis-aligned bounding box for this object
     * @param output_box Output AABB
     * @return true if this object has a bounding box
     *
     * Some objects like infinite planes don't have finite bounding boxes.
     * For such objects, this method returns false.
     */
    virtual bool bounding_box(AABB& output_box) const = 0;
};
