#pragma once

#include <glm/glm.hpp>
#include "Ray.h"

/**
 * @brief Sphere Class - Basic geometric primitive for ray tracing
 * 
 * A sphere is defined mathematically as the set of all points at distance r from center C:
 * ||P - C|| = r
 * Or equivalently: (P - C) · (P - C) = r²
 * 
 * Where:
 * - P is any point on the sphere surface
 * - C is the center of the sphere
 * - r is the radius
 * - || || denotes the length (magnitude) of a vector
 * - · denotes the dot product
 */
class Sphere {
public:
    // ========== MEMBER VARIABLES ==========
    
    /**
     * @brief Center position of the sphere in 3D space
     */
    glm::vec3 center;
    
    /**
     * @brief Radius of the sphere
     */
    float radius;
    
    /**
     * @brief Color of the sphere (RGB values typically in range [0, 1])
     */
    glm::vec3 color;

    // ========== CONSTRUCTORS ==========
    
    /**
     * @brief Default constructor - creates a unit sphere at origin
     */
    Sphere() : center(0.0f, 0.0f, 0.0f), radius(1.0f), color(1.0f, 1.0f, 1.0f) {}
    
    /**
     * @brief Parameterized constructor
     * @param center The center position of the sphere
     * @param radius The radius of the sphere
     * @param color The RGB color of the sphere
     */
    Sphere(const glm::vec3& center, float radius, const glm::vec3& color = glm::vec3(1.0f))
        : center(center), radius(radius), color(color) {}

    // ========== RAY-SPHERE INTERSECTION ==========
    
    /**
     * @brief Test if a ray intersects this sphere
     * @param ray The ray to test intersection with
     * @param t_min Minimum valid t value (to avoid self-intersection)
     * @param t_max Maximum valid t value (for optimization)
     * @param t Output parameter - stores the t value of the closest intersection
     * @return true if intersection found, false otherwise
     * 
     * MATHEMATICAL DERIVATION:
     * ========================
     * 
     * We want to find where ray P(t) = A + t*b intersects the sphere.
     * Sphere equation: (P - C) · (P - C) = r²
     * 
     * Substitute ray equation into sphere equation:
     * (A + t*b - C) · (A + t*b - C) = r²
     * 
     * Let oc = A - C (vector from sphere center to ray origin)
     * (oc + t*b) · (oc + t*b) = r²
     * 
     * Expand the dot product:
     * (oc · oc) + 2*t*(oc · b) + t²*(b · b) = r²
     * 
     * Rearrange into standard quadratic form: at² + bt + c = 0
     * (b · b)*t² + 2*(oc · b)*t + (oc · oc) - r² = 0
     * 
     * Where:
     * a = b · b (dot product of direction with itself = length²)
     * b = 2 * (oc · b)
     * c = (oc · oc) - r²
     * 
     * Quadratic formula: t = (-b ± √(b² - 4ac)) / 2a
     * 
     * Discriminant: Δ = b² - 4ac
     * - If Δ < 0: No intersection (ray misses sphere)
     * - If Δ = 0: One intersection (ray is tangent to sphere)
     * - If Δ > 0: Two intersections (ray enters and exits sphere)
     * 
     * For ray tracing, we typically want the closest positive t value
     * (the first intersection in front of the ray origin).
     * 
     * OPTIMIZATION NOTE:
     * We can simplify by using b' = oc · direction (instead of 2*oc · direction)
     * Then discriminant = b'² - ac, and t = (-b' ± √discriminant) / a
     * 
     * TODO: Implement this function
     * Steps:
     * 1. Calculate oc = ray.origin - center
     * 2. Calculate a = glm::dot(ray.direction, ray.direction)
     * 3. Calculate b = glm::dot(oc, ray.direction)
     * 4. Calculate c = glm::dot(oc, oc) - radius * radius
     * 5. Calculate discriminant = b*b - a*c
     * 6. If discriminant < 0, return false (no intersection)
     * 7. Calculate t = (-b - sqrt(discriminant)) / a (closest intersection)
     * 8. Check if t is in valid range [t_min, t_max]
     * 9. If valid, store t in output parameter and return true
     * 10. Otherwise, check the other solution: t = (-b + sqrt(discriminant)) / a
     */
    bool intersect(const Ray& ray, float t_min, float t_max, float& t) const {
        // TODO: Implement ray-sphere intersection
        // Hint: Follow the mathematical derivation above
        
        return false; // Placeholder
    }

    /**
     * @brief Calculate the surface normal at a given point on the sphere
     * @param point A point on the sphere's surface
     * @return The outward-pointing unit normal vector at that point
     * 
     * MATHEMATICAL DERIVATION:
     * ========================
     * 
     * For a sphere centered at C, the normal at any point P on the surface
     * is simply the vector from the center to that point, normalized:
     * 
     * N = (P - C) / ||P - C||
     * N = (P - C) / r
     * 
     * Since P is on the sphere surface, ||P - C|| = r
     * 
     * The normal always points outward from the sphere's center.
     * 
     * In ray tracing, normals are used for:
     * - Shading calculations (Lambert's law, Phong shading)
     * - Determining reflection directions
     * - Determining if ray hits front face or back face
     * 
     * TODO: Implement this function
     * Hint: Subtract center from point, then normalize the result
     * GLM provides glm::normalize() for normalization
     */
    glm::vec3 normal_at(const glm::vec3& point) const {
        // TODO: Calculate and return the unit normal vector at the given point
        return glm::vec3(0.0f, 1.0f, 0.0f); // Placeholder
    }
};

/**
 * CONCEPTUAL NOTES FOR RAY TRACING:
 * 
 * 1. Why t_min and t_max?
 *    - t_min (usually small positive value like 0.001): Prevents self-intersection
 *      When a ray starts from a surface, floating-point errors might make it
 *      immediately intersect that same surface again. t_min > 0 avoids this.
 *    - t_max: Optimization to only consider intersections within a certain range
 * 
 * 2. Multiple Intersections:
 *    - A ray can intersect a sphere at 0, 1, or 2 points
 *    - We usually want the closest positive intersection (smallest t > 0)
 *    - The first solution t₁ = (-b - √Δ)/2a is always closer than t₂ = (-b + √Δ)/2a
 * 
 * 3. Inside vs Outside:
 *    - If ray origin is inside sphere: first intersection is negative, second is positive
 *    - If ray origin is outside: both intersections are positive (if they exist)
 *    - We typically only render the outside of spheres in basic ray tracers
 * 
 * 4. Normal Direction:
 *    - Normals point outward by definition
 *    - To determine if ray hits front face: check if ray.direction · normal < 0
 *    - For transparent objects, you might need to handle internal reflections
 */
