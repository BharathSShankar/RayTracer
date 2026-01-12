#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>

/**
 * @brief Sphere Class - Now integrated with polymorphic architecture
 * 
 * A sphere is defined mathematically as the set of all points at distance r from center C:
 * ||P - C|| = r
 * Or equivalently: (P - C) · (P - C) = r²
 * 
 * This class now inherits from Hittable, making it part of a unified system
 * where different geometric primitives can be treated uniformly.
 * 
 * LEARNING OBJECTIVES:
 * - Understand how to refactor existing code to use inheritance
 * - See the benefits of polymorphism in practice
 * - Learn to adapt existing algorithms to new interfaces
 */
class Sphere : public Hittable {
private:
    glm::vec3 center;                     // Center position of the sphere
    float radius;                         // Radius of the sphere
    std::shared_ptr<Material> material;   // Material properties
    
public:
    /**
     * @brief Construct a sphere
     * @param center The center position
     * @param radius The radius
     * @param material The material for this sphere
     */
    Sphere(const glm::vec3& center, float radius, std::shared_ptr<Material> material)
        : center(center), radius(radius), material(material) {}
    
    /**
     * @brief Test ray-sphere intersection (updated to use Hittable interface)
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @param record Output hit record
     * @return true if intersection found
     * 
     * TODO: Adapt the existing intersection code to use the new HitRecord structure
     * 
     * TASK:
     * You already implemented ray-sphere intersection in the old Sphere class.
     * Now you need to adapt it to work with the new architecture:
     * 
     * 1. Copy your intersection algorithm from the old code
     * 2. Instead of returning t via reference parameter, store it in record.t
     * 3. Calculate the hit point: record.point = ray.at(t)
     * 4. Calculate the outward normal: outward_normal = (record.point - center) / radius
     * 5. Use record.set_face_normal(ray, outward_normal) to set the normal
     * 6. Store the material: record.material = this->material
     * 7. Return true if intersection found, false otherwise
     * 
     * HINT: The intersection math is the SAME as before!
     * Only the way you package the results has changed.
     * 
     * REFRESHER - Ray-Sphere Intersection:
     * ====================================
     * 
     * Ray: P(t) = origin + t * direction
     * Sphere: (P - C) · (P - C) = r²
     * 
     * Substitute and rearrange to get quadratic equation:
     * at² + 2bt + c = 0
     * 
     * Where:
     * oc = ray.origin - center
     * a = dot(ray.direction, ray.direction)
     * b = dot(oc, ray.direction)
     * c = dot(oc, oc) - radius²
     * 
     * discriminant = b² - ac
     * 
     * If discriminant < 0: no intersection
     * If discriminant >= 0: 
     *   t = (-b ± sqrt(discriminant)) / a
     *   Try closer root first (-), then farther root (+)
     *   Accept first t in range [t_min, t_max]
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
     * @brief Get the sphere's center (useful for debugging and testing)
     * @return The center position
     */
    glm::vec3 get_center() const { return center; }
    
    /**
     * @brief Get the sphere's radius (useful for debugging and testing)
     * @return The radius
     */
    float get_radius() const { return radius; }
};

/**
 * ===================================================================================
 * REFACTORING NOTES - OLD vs NEW
 * ===================================================================================
 * 
 * OLD DESIGN:
 * -----------
 * class Sphere {
 *     glm::vec3 center, color;
 *     float radius;
 *     bool intersect(ray, t_min, t_max, t&) const;
 *     glm::vec3 normal_at(point) const;
 *     glm::vec3 color; // Stored directly
 * };
 * 
 * Problems:
 * - Can't treat different shapes uniformly
 * - Color mixed with geometry
 * - Each shape needs its own loop in ray tracer
 * - Hard to extend with new features
 * 
 * NEW DESIGN:
 * -----------
 * class Sphere : public Hittable {
 *     glm::vec3 center;
 *     float radius;
 *     std::shared_ptr<Material> material;
 *     virtual bool hit(ray, t_min, t_max, HitRecord&) const override;
 * };
 * 
 * Benefits:
 * - Polymorphism: treat all shapes the same way
 * - Separation of concerns: geometry vs material
 * - Easy to add new shapes without changing existing code
 * - Material system enables complex shading
 * - HitRecord bundles all intersection data together
 * 
 * ===================================================================================
 * MIGRATION GUIDE
 * ===================================================================================
 * 
 * If you had working code before:
 * 
 * 1. Your intersection MATH doesn't change
 * 2. Your normal calculation doesn't change
 * 3. Only the way you PACKAGE results changes:
 *    
 *    Before:
 *      t = computed_value;
 *      return true;
 *    
 *    After:
 *      record.t = computed_value;
 *      record.point = ray.at(computed_value);
 *      record.set_face_normal(ray, outward_normal);
 *      record.material = this->material;
 *      return true;
 * 
 * 4. Remove the separate normal_at() function - it's now integrated
 * 5. Remove the color member - it's now in the Material
 * 
 * ===================================================================================
 * WHY THIS REFACTORING MATTERS
 * ===================================================================================
 * 
 * With the old design, the main rendering loop looked like:
 * 
 *   for (sphere : spheres) {
 *       if (sphere.intersect(...)) { ... }
 *   }
 *   for (plane : planes) {
 *       if (plane.intersect(...)) { ... }
 *   }
 *   for (triangle : triangles) {
 *       if (triangle.intersect(...)) { ... }
 *   }
 * 
 * With the new design:
 * 
 *   for (object : scene.objects) {  // All shapes in one list!
 *       if (object->hit(...)) { ... }
 *   }
 * 
 * This is the power of polymorphism - write code once, works for all types!
 * 
 * ===================================================================================
 * SMART POINTERS - WHY std::shared_ptr?
 * ===================================================================================
 * 
 * Material is stored as std::shared_ptr<Material> because:
 * 
 * 1. Multiple objects can share the same material
 *    sphere1->material points to same material as sphere2->material
 *    Saves memory and allows easy updates
 * 
 * 2. Automatic memory management
 *    When last object using a material is destroyed, material is freed
 *    No manual delete needed - no memory leaks!
 * 
 * 3. Polymorphic behavior
 *    Material is abstract - we store Lambertian, Metal, or Dielectric
 *    shared_ptr handles the polymorphic deletion correctly
 * 
 * Example usage:
 *   auto red_diffuse = std::make_shared<Lambertian>(vec3(1, 0, 0));
 *   auto sphere1 = std::make_shared<Sphere>(center1, radius1, red_diffuse);
 *   auto sphere2 = std::make_shared<Sphere>(center2, radius2, red_diffuse);
 *   // Both spheres share the same material!
 * 
 * ===================================================================================
 */
