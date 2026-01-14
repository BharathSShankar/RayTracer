#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>

/**
 * @brief Sphere primitive - defined by center point and radius
 */
class Sphere : public Hittable {
private:
    glm::vec3 center;                     // Center position of the sphere
    float radius;                         // Radius of the sphere
    std::shared_ptr<Material> material;   // Material properties
    
public:
    Sphere(const glm::vec3& center, float radius, std::shared_ptr<Material> material)
        : center(center), radius(radius), material(material) {}
    
    /**
     * @brief Test ray-sphere intersection using quadratic equation
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @param record Output hit record
     * @return true if intersection found
     *
     * Uses the quadratic formula to solve for ray-sphere intersection:
     * - oc = ray.origin - center
     * - a = dot(ray.direction, ray.direction)
     * - b = dot(oc, ray.direction)
     * - c = dot(oc, oc) - radius²
     * - discriminant = b² - ac
     *
     * Returns closest valid intersection in range [t_min, t_max]
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        // YOUR CODE HERE
        // Implement the ray-sphere intersection
        // Fill in the HitRecord with all required information
        // Return true if hit, false if miss
        glm::vec3 oc = ray.origin - center;
        
        float a = glm::dot(ray.direction, ray.direction);
        float b = glm::dot(oc, ray.direction);
        float c = glm::dot(oc, oc) - radius * radius;
        float discriminant = b * b - a * c;

        if (discriminant < 0) {
            return false; // No intersection
        }

        float sqrt_discriminant = sqrt(discriminant);
        // Find the nearest root that lies in the acceptable range

        float root = (-b - sqrt_discriminant) / a;
        
        if (root < t_min || root > t_max) {
            root = (-b + sqrt_discriminant) / a;
            if (root < t_min || root > t_max) {
                return false; // No valid intersection in range
            }
        }

        // Fill in the hit record
        record.t = root;
        record.point = ray.at(record.t);

        glm::vec3 outward_normal = (record.point - center) / radius;
        record.set_face_normal(ray, outward_normal);

        record.material = this->material;
        
        return true;
    }
    
    /**
     * @brief Get the bounding box for this sphere
     * The AABB for a sphere is simply center ± radius in each dimension
     */
    virtual bool bounding_box(AABB& output_box) const override {
        output_box = AABB(
            center - glm::vec3(radius),
            center + glm::vec3(radius)
        );
        return true;
    }
    
    glm::vec3 get_center() const { return center; }
    float get_radius() const { return radius; }
};
