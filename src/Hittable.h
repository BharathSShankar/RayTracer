#pragma once

#include <glm/glm.hpp>
#include "Ray.h"
#include <memory>

// Forward declaration to avoid circular dependency
class Material;

/**
 * @brief HitRecord - Contains information about a ray-object intersection
 * 
 * When a ray hits a surface, we need to store various information about
 * the intersection point. This struct bundles all that data together.
 * 
 * LEARNING OBJECTIVES:
 * - Understand how structs group related data
 * - Learn about surface properties needed for shading
 * - Understand front-face vs back-face hits
 */
struct HitRecord {
    glm::vec3 point;              // The 3D position where ray hit the surface
    glm::vec3 normal;             // Surface normal at hit point (always points outward)
    float t;                      // Distance along ray where intersection occurred
    bool front_face;              // Did ray hit the front face or back face?
    std::shared_ptr<Material> material; // Material properties of the hit surface
    
    /**
     * @brief Set the surface normal, ensuring it always points against the ray
     * @param ray The incoming ray
     * @param outward_normal The geometric outward normal of the surface
     * 
     * TODO: Implement this function
     * 
     * TASK:
     * This function should determine whether the ray hit the front or back face
     * of the surface, and set the normal to always point against the ray direction.
     * 
     * HINTS:
     * - Use dot product to determine if ray is hitting front or back face
     * - If dot(ray.direction, outward_normal) < 0, ray is hitting front face
     * - front_face should be true if hitting front, false if hitting back
     * - normal should always point opposite to ray direction (for consistent shading)
     * - If front face: normal = outward_normal
     * - If back face: normal = -outward_normal
     * 
     * CONCEPTS TO RESEARCH:
     * - Why do we want normals to always point against the ray?
     * - What is the difference between front-face and back-face hits?
     * - How does this help with refraction and transparency later?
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
 * 
 * This is a polymorphic base class that allows us to treat different
 * geometric primitives (spheres, planes, triangles, boxes) uniformly.
 * 
 * LEARNING OBJECTIVES:
 * - Understand abstract base classes and pure virtual functions
 * - Learn about polymorphism and runtime dispatch
 * - Understand the "virtual destructor" pattern for base classes
 * - Learn about the "interface" design pattern
 * 
 * KEY C++ CONCEPTS:
 * - "virtual" keyword: Enables runtime polymorphism
 * - "= 0" syntax: Makes function pure virtual (must be overridden)
 * - Virtual destructor: Essential for proper cleanup in inheritance hierarchies
 * - std::shared_ptr: Smart pointer for automatic memory management
 */
class Hittable {
public:
    /**
     * @brief Virtual destructor (essential for base classes!)
     * 
     * WHY VIRTUAL DESTRUCTOR?
     * When you delete a derived object through a base class pointer,
     * without a virtual destructor, only the base class destructor runs.
     * This leads to memory leaks and undefined behavior.
     * 
     * RULE: Always make destructors virtual in base classes.
     */
    virtual ~Hittable() = default;
    
    /**
     * @brief Pure virtual function - test if ray hits this object
     * @param ray The ray to test intersection with
     * @param t_min Minimum valid t value (avoid self-intersection)
     * @param t_max Maximum valid t value (optimization)
     * @param record Output parameter - stores hit information if intersection found
     * @return true if intersection found in valid range, false otherwise
     * 
     * This is a PURE VIRTUAL function (= 0), meaning:
     * - Hittable cannot be instantiated directly (it's abstract)
     * - All derived classes MUST implement this function
     * - This creates a common interface for all geometric primitives
     * 
     * Each derived class (Sphere, Plane, Triangle, Box) will implement
     * its own intersection algorithm based on its geometry.
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const = 0;
};

/**
 * ===================================================================================
 * DESIGN PHILOSOPHY - WHY THIS ARCHITECTURE?
 * ===================================================================================
 * 
 * 1. POLYMORPHISM:
 *    Instead of writing separate code for each object type, we can have a single
 *    loop that calls hit() on any Hittable object. C++ will automatically call
 *    the correct implementation based on the actual object type.
 * 
 * 2. EXTENSIBILITY:
 *    Adding new primitives is easy: just derive from Hittable and implement hit().
 *    No need to modify existing code - follows the Open/Closed Principle.
 * 
 * 3. UNIFORM INTERFACE:
 *    All objects respond to the same hit() function, making the ray tracing
 *    loop clean and simple.
 * 
 * EXAMPLE USAGE:
 * 
 *    std::vector<std::shared_ptr<Hittable>> objects;
 *    objects.push_back(std::make_shared<Sphere>(...));
 *    objects.push_back(std::make_shared<Plane>(...));
 *    objects.push_back(std::make_shared<Triangle>(...));
 *    
 *    // Single loop handles all types!
 *    for (const auto& object : objects) {
 *        if (object->hit(ray, t_min, t_max, record)) {
 *            // Handle hit...
 *        }
 *    }
 * 
 * ===================================================================================
 * LEARNING RESOURCES:
 * ===================================================================================
 * 
 * Research these C++ concepts:
 * - Pure virtual functions and abstract classes
 * - Virtual function tables (vtables) and dynamic dispatch
 * - Smart pointers (std::shared_ptr, std::unique_ptr)
 * - The virtual destructor problem
 * - Interface vs implementation inheritance
 * 
 * ===================================================================================
 */
