#pragma once

#include <glm/glm.hpp>

/**
 * @brief Ray Class - Fundamental ray tracing primitive
 * 
 * A ray is defined mathematically as:
 * P(t) = A + t*b
 * 
 * Where:
 * - P(t) is a point along the ray at parameter t
 * - A is the ray origin (starting point)
 * - b is the ray direction vector
 * - t is a scalar parameter (typically t >= 0)
 * 
 * In ray tracing:
 * - Each pixel shoots one or more rays into the scene
 * - We test if these rays intersect with objects
 * - The parameter t tells us the distance along the ray where an intersection occurs
 * 
 * Example:
 * - If origin = (0, 0, 0) and direction = (1, 0, 0)
 * - At t=0: point is (0, 0, 0)
 * - At t=1: point is (1, 0, 0)
 * - At t=2: point is (2, 0, 0)
 */
class Ray {
public:
    // ========== MEMBER VARIABLES ==========
    
    /**
     * @brief Ray origin point (starting position)
     */
    glm::vec3 origin;
    
    /**
     * @brief Ray direction vector
     * Note: Should typically be normalized (unit length) for consistent t values,
     * but not strictly required for correctness
     */
    glm::vec3 direction;

    // ========== CONSTRUCTORS ==========
    
    /**
     * @brief Default constructor - creates a ray at origin pointing in +X direction
     */
    Ray() : origin(0.0f, 0.0f, 0.0f), direction(1.0f, 0.0f, 0.0f) {}
    
    /**
     * @brief Parameterized constructor
     * @param origin The starting point of the ray
     * @param direction The direction vector of the ray
     */
    Ray(const glm::vec3& origin, const glm::vec3& direction) 
        : origin(origin), direction(direction) {}

    // ========== RAY EVALUATION ==========
    
    /**
     * @brief Calculate a point along the ray at parameter t
     * @param t The distance parameter along the ray
     * @return The 3D point at position origin + t * direction
     *
     * Mathematical formula: P(t) = A + t*b
     *
     * Implementation:
     * Returns the point along the ray by evaluating the parametric equation.
     * For t=0, returns the origin. For t>0, returns points ahead of the origin
     * in the direction of the ray. For t<0, returns points behind the origin.
     *
     * Usage in ray tracing:
     * - When we find an intersection at distance t, we can compute
     *   the exact 3D position where the ray hit the surface
     * - This position is then used for shading calculations and normal computation
     *
     * Example:
     * If origin = (0,0,0) and direction = (1,0,0):
     * - at(0.0) returns (0,0,0)
     * - at(1.0) returns (1,0,0)
     * - at(2.5) returns (2.5,0,0)
     */
    glm::vec3 at(float t) const {
        return origin + t * direction;
    }
};

/**
 * CONCEPTUAL NOTES FOR RAY TRACING:
 * 
 * 1. Camera Rays:
 *    - Origin: Camera position
 *    - Direction: Computed from pixel coordinates and camera parameters
 *    - Used to determine what the camera "sees" at each pixel
 * 
 * 2. Shadow Rays:
 *    - Origin: Point on a surface (slightly offset to avoid self-intersection)
 *    - Direction: Towards light source
 *    - Used to test if a point is in shadow
 * 
 * 3. Reflection Rays:
 *    - Origin: Point of intersection
 *    - Direction: Reflected direction based on surface normal
 *    - Used for mirror-like reflections
 * 
 * 4. Ray-Object Intersection:
 *    - We solve for t where the ray equation equals the object's surface equation
 *    - For a sphere: ||P(t) - C||² = r²
 *    - This gives us a quadratic equation to solve
 *    - Valid intersections have t > 0 (in front of ray origin)
 */
