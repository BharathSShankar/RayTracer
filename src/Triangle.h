#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>

/**
 * @brief Triangle primitive
 * 
 * A triangle is the fundamental polygon in computer graphics, defined by three vertices.
 * 
 * LEARNING OBJECTIVES:
 * - Implement the Möller-Trumbore ray-triangle intersection algorithm
 * - Understand barycentric coordinates
 * - Learn about edge functions and cross products
 * - Practice efficient geometric algorithms
 */
class Triangle : public Hittable {
private:
    glm::vec3 v0, v1, v2;                 // Three vertices of the triangle
    glm::vec3 normal;                     // Precomputed surface normal
    std::shared_ptr<Material> material;   // Material properties
    
public:
    /**
     * @brief Construct a triangle from three vertices
     * @param v0 First vertex
     * @param v1 Second vertex
     * @param v2 Third vertex
     * @param material Material for this triangle
     * 
     * TODO: Implement constructor
     * 
     * TASK:
     * 1. Store the three vertices
     * 2. Calculate and store the surface normal
     * 3. Store the material
     * 
     * NORMAL CALCULATION:
     * The normal of a triangle is perpendicular to its surface.
     * Use the cross product:
     * 
     * edge1 = v1 - v0
     * edge2 = v2 - v0
     * normal = normalize(cross(edge1, edge2))
     * 
     * IMPORTANT: Vertex order matters!
     * - Vertices should be in counter-clockwise order when viewed from front
     * - Right-hand rule: curl fingers from v0→v1→v2, thumb points in normal direction
     * 
     * HINT:
     * Use glm::cross() and glm::normalize()
     */
    Triangle(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, 
             std::shared_ptr<Material> material) {
        // YOUR CODE HERE
        // Store vertices
        // Calculate normal using cross product
        // Store material
    }
    
    /**
     * @brief Test ray-triangle intersection using Möller-Trumbore algorithm
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @param record Output hit record
     * @return true if intersection found
     * 
     * TODO: Implement this function!
     * 
     * MÖLLER-TRUMBORE ALGORITHM:
     * ==========================
     * 
     * This is one of the most efficient ray-triangle intersection algorithms.
     * It computes intersection and barycentric coordinates simultaneously.
     * 
     * MATHEMATICAL FOUNDATION:
     * 
     * Any point P on a triangle can be expressed using barycentric coordinates:
     * P = (1 - u - v) * v0 + u * v1 + v * v2
     * 
     * Where:
     * - u, v are barycentric coordinates
     * - u >= 0, v >= 0, u + v <= 1 (inside triangle)
     * 
     * Ray equation: P(t) = origin + t * direction
     * 
     * Setting them equal:
     * origin + t * direction = (1 - u - v) * v0 + u * v1 + v * v2
     * 
     * Rearranging:
     * origin + t * direction = v0 + u * (v1 - v0) + v * (v2 - v0)
     * t * direction = (v0 - origin) + u * edge1 + v * edge2
     * 
     * Where edge1 = v1 - v0, edge2 = v2 - v0
     * 
     * This is a system of 3 equations with 3 unknowns (t, u, v).
     * Using Cramer's rule and cross products:
     * 
     * ALGORITHM STEPS:
     * 
     * 1. Compute edges:
     *    edge1 = v1 - v0
     *    edge2 = v2 - v0
     * 
     * 2. Compute determinant:
     *    h = cross(ray.direction, edge2)
     *    a = dot(edge1, h)
     * 
     * 3. Check if ray is parallel to triangle:
     *    if (abs(a) < epsilon) return false
     * 
     * 4. Compute u coordinate:
     *    f = 1.0 / a
     *    s = ray.origin - v0
     *    u = f * dot(s, h)
     * 
     * 5. Check if u is in valid range:
     *    if (u < 0.0 || u > 1.0) return false
     * 
     * 6. Compute v coordinate:
     *    q = cross(s, edge1)
     *    v = f * dot(ray.direction, q)
     * 
     * 7. Check if v is in valid range and u+v <= 1:
     *    if (v < 0.0 || u + v > 1.0) return false
     * 
     * 8. Compute t:
     *    t = f * dot(edge2, q)
     * 
     * 9. Check if t is in valid range:
     *    if (t < t_min || t > t_max) return false
     * 
     * 10. Fill HitRecord and return true:
     *     record.t = t
     *     record.point = ray.at(t)
     *     record.set_face_normal(ray, normal)
     *     record.material = material
     *     return true
     * 
     * UNDERSTANDING THE ALGORITHM:
     * - 'a' (determinant) tells us if ray and triangle are parallel
     * - 'u' and 'v' are barycentric coordinates
     * - Checking u, v, and u+v ensures point is inside the triangle
     * - The algorithm is fast because it avoids computing the plane equation
     * 
     * HINTS:
     * - Use glm::cross() for cross products
     * - Use glm::dot() for dot products
     * - Use epsilon = 1e-8 for the parallel check
     * - The algorithm naturally handles backface culling if you check sign of 'a'
     * 
     * DEBUGGING:
     * - Test with a simple triangle in the XY plane
     * - Verify normal calculation is correct
     * - Print u, v values to check barycentric coordinates
     * - Test rays that should hit center, edges, and corners
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        // YOUR CODE HERE
        
        // Step 1: Compute edges
        
        // Step 2: Compute determinant
        
        // Step 3: Check parallel
        
        // Step 4: Compute u
        
        // Step 5: Check u bounds
        
        // Step 6: Compute v
        
        // Step 7: Check v bounds and u+v
        
        // Step 8: Compute t
        
        // Step 9: Check t bounds
        
        // Step 10: Fill record and return true
        
        return false; // Replace this
    }
};

/**
 * ===================================================================================
 * BARYCENTRIC COORDINATES - DEEPER UNDERSTANDING
 * ===================================================================================
 * 
 * Barycentric coordinates (u, v, w) represent any point in a triangle as a weighted
 * combination of its vertices, where w = 1 - u - v.
 * 
 * PROPERTIES:
 * - u, v, w are all in [0, 1]
 * - u + v + w = 1
 * - Point P = u*v0 + v*v1 + w*v2
 * 
 * GEOMETRIC MEANING:
 * - At v0: (u=0, v=0, w=1)
 * - At v1: (u=1, v=0, w=0)
 * - At v2: (u=0, v=1, w=0)
 * - At center: (u=1/3, v=1/3, w=1/3)
 * - On edge v0-v1: v=0
 * - On edge v1-v2: w=0
 * - On edge v2-v0: u=0
 * 
 * USES IN GRAPHICS:
 * - Texture coordinate interpolation
 * - Vertex color interpolation
 * - Normal interpolation (smooth shading)
 * - Any per-vertex attribute interpolation
 * 
 * ===================================================================================
 * MÖLLER-TRUMBORE VS OTHER METHODS
 * ===================================================================================
 * 
 * Alternative approach (less efficient):
 * 1. Compute plane equation from triangle
 * 2. Find ray-plane intersection
 * 3. Check if intersection point is inside triangle (using edge tests)
 * 
 * Why Möller-Trumbore is better:
 * - Computes everything in one pass
 * - Gives barycentric coordinates for free
 * - Fewer operations (no divisions until necessary)
 * - Better numerical stability
 * 
 * ===================================================================================
 * OPTIMIZATION TIPS
 * ===================================================================================
 * 
 * For static scenes:
 * - Precompute edge1 and edge2 in constructor
 * - Store them as member variables
 * - Saves computation on every ray intersection
 * 
 * For backface culling:
 * - Check sign of 'a' determinant
 * - If a < 0, ray hits back face (can skip if only front faces matter)
 * - Saves computation for closed meshes
 * 
 * For meshes:
 * - Use spatial data structures (BVH, kd-tree)
 * - Group triangles for efficient traversal
 * - Most rays won't hit most triangles
 * 
 * ===================================================================================
 * ADVANCED TOPICS TO EXPLORE
 * ===================================================================================
 * 
 * 1. Smooth shading:
 *    - Store per-vertex normals instead of face normal
 *    - Interpolate using barycentric coordinates
 *    - Creates smooth appearance from flat triangles
 * 
 * 2. Texture mapping:
 *    - Add UV coordinates to each vertex
 *    - Interpolate using barycentric coordinates
 *    - Sample texture at interpolated UV
 * 
 * 3. Mesh loading:
 *    - Parse OBJ, PLY, or STL files
 *    - Create triangle soup from mesh data
 *    - Build BVH for fast intersection
 * 
 * 4. Degenerate triangles:
 *    - Zero-area triangles (collinear vertices)
 *    - Check determinant is not too small
 *    - Handle or reject during mesh loading
 * 
 * ===================================================================================
 */
