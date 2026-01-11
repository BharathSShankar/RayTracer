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
     * Rearrange into standard quadratic form: at² + 2bt + c = 0
     * (b · b)*t² + 2*(oc · b)*t + (oc · oc) - r² = 0
     *
     * OPTIMIZATION: Using simplified quadratic form
     * Let b' = oc · direction (instead of 2*oc · direction)
     * Then: a*t² + 2*b'*t + c = 0
     *
     * Where:
     * a = direction · direction (squared length of direction)
     * b' = oc · direction
     * c = (oc · oc) - r²
     *
     * Discriminant: Δ = b'² - ac
     * - If Δ < 0: No intersection (ray misses sphere)
     * - If Δ = 0: One intersection (ray is tangent to sphere)
     * - If Δ > 0: Two intersections (ray enters and exits sphere)
     *
     * Solutions: t = (-b' ± √Δ) / a
     *
     * IMPLEMENTATION:
     * The code first checks the closer root (-b' - √Δ)/a. If it's in the valid
     * range [t_min, t_max], we return it immediately. Otherwise, we check the
     * farther root (-b' + √Δ)/a. This ensures we always get the closest valid
     * intersection in front of the ray.
     */
    bool intersect(const Ray& ray, float t_min, float t_max, float& t) const {
        // Vector from sphere center to ray origin
        glm::vec3 oc = ray.origin - center;

        // Quadratic coefficients (using optimized form)
        float a = glm::dot(ray.direction, ray.direction);
        float b = glm::dot(oc, ray.direction);
        float c = glm::dot(oc, oc) - radius * radius;
        
        // Calculate discriminant
        float discriminant = b * b - a * c;

        if (discriminant < 0) {
            return false; // No intersection - ray misses sphere
        }
        
        float sqrt_discriminant = sqrt(discriminant);

        // Check the closer root first: (-b - √discriminant) / a
        float temp = (-b - sqrt_discriminant) / a;
        if (temp < t_max && temp > t_min) {
            t = temp;
            return true;
        }
        
        // Check the farther root: (-b + √discriminant) / a
        temp = (-b + sqrt_discriminant) / a;
        if (temp < t_max && temp > t_min) {
            t = temp;
            return true;
        }

        return false; // Both roots outside valid range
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
     * IMPLEMENTATION:
     * The function computes (point - center) to get the vector from center to point,
     * then normalizes it to unit length using GLM's normalize(). This gives us the
     * outward-pointing surface normal, which is essential for lighting calculations.
     *
     * Example:
     * For a unit sphere at origin, the point (0, 1, 0) has normal (0, 1, 0).
     * For a sphere centered at (1, 0, 0), the point (1, 2, 0) has normal (0, 1, 0).
     */
    glm::vec3 normal_at(const glm::vec3& point) const {
        return glm::normalize(point - center);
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
