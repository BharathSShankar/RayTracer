#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>
#include <algorithm>

/**
 * @brief Axis-Aligned Bounding Box (AABB) primitive
 * 
 * A box aligned with the coordinate axes, defined by minimum and maximum corners.
 * 
 * LEARNING OBJECTIVES:
 * - Implement slab method for ray-box intersection
 * - Understand axis-aligned bounding volumes
 * - Learn optimization techniques for ray tracing
 * - Practice min/max operations
 */
class Box : public Hittable {
private:
    glm::vec3 min_corner;                 // Minimum corner (x_min, y_min, z_min)
    glm::vec3 max_corner;                 // Maximum corner (x_max, y_max, z_max)
    std::shared_ptr<Material> material;   // Material properties
    
public:
    /**
     * @brief Construct an axis-aligned box
     * @param min_corner The minimum corner of the box
     * @param max_corner The maximum corner of the box
     * @param material Material for this box
     * 
     * TODO: Implement constructor
     * 
     * TASK:
     * 1. Store min_corner
     * 2. Store max_corner
     * 3. Store material
     * 
     * IMPORTANT:
     * Ensure min_corner.x <= max_corner.x (and same for y, z)
     * If user passes them backwards, swap them!
     * 
     * HINT:
     * Use std::min() and std::max() for each component, or
     * use glm::min() and glm::max() for vector operations
     */
    Box(const glm::vec3& corner1, const glm::vec3& corner2, std::shared_ptr<Material> material) {
        // YOUR CODE HERE
        // Ensure min_corner has minimum values
        // Ensure max_corner has maximum values
        // Store material
    }
    
    /**
     * @brief Test ray-box intersection using slab method
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @param record Output hit record
     * @return true if intersection found
     * 
     * TODO: Implement this function!
     * 
     * SLAB METHOD FOR RAY-AABB INTERSECTION:
     * =======================================
     * 
     * An AABB can be viewed as the intersection of three slabs:
     * - X slab: space between planes x = min_corner.x and x = max_corner.x
     * - Y slab: space between planes y = min_corner.y and y = max_corner.y
     * - Z slab: space between planes z = min_corner.z and z = max_corner.z
     * 
     * A ray intersects the box if and only if it's inside all three slabs simultaneously.
     * 
     * MATHEMATICAL FOUNDATION:
     * 
     * For each axis (let's use X as example):
     * 
     * Ray equation: x(t) = origin.x + t * direction.x
     * 
     * Find t where ray enters X slab:
     *   origin.x + t_near_x * direction.x = min_corner.x
     *   t_near_x = (min_corner.x - origin.x) / direction.x
     * 
     * Find t where ray exits X slab:
     *   origin.x + t_far_x * direction.x = max_corner.x
     *   t_far_x = (max_corner.x - origin.x) / direction.x
     * 
     * If direction.x < 0, ray travels backwards, so swap t_near_x and t_far_x
     * 
     * ALGORITHM:
     * 
     * 1. For each axis (X, Y, Z), compute t_near and t_far:
     * 
     *    X axis:
     *      t_near_x = (min_corner.x - ray.origin.x) / ray.direction.x
     *      t_far_x = (max_corner.x - ray.origin.x) / ray.direction.x
     *      if (t_near_x > t_far_x) swap(t_near_x, t_far_x)
     * 
     *    Y axis:
     *      t_near_y = (min_corner.y - ray.origin.y) / ray.direction.y
     *      t_far_y = (max_corner.y - ray.origin.y) / ray.direction.y
     *      if (t_near_y > t_far_y) swap(t_near_y, t_far_y)
     * 
     *    Z axis:
     *      t_near_z = (min_corner.z - ray.origin.z) / ray.direction.z
     *      t_far_z = (max_corner.z - ray.origin.z) / ray.direction.z
     *      if (t_near_z > t_far_z) swap(t_near_z, t_far_z)
     * 
     * 2. Find overall entry and exit points:
     *    t_enter = max(t_near_x, t_near_y, t_near_z)
     *    t_exit = min(t_far_x, t_far_y, t_far_z)
     * 
     * 3. Check intersection conditions:
     *    - If t_enter > t_exit: ray misses the box
     *    - If t_exit < t_min: box is behind ray
     *    - If t_enter > t_max: box is too far
     *    - Otherwise: intersection found!
     * 
     * 4. Determine which face was hit (for normal calculation):
     *    - If t_enter is from X slab: hit left or right face
     *    - If t_enter is from Y slab: hit bottom or top face
     *    - If t_enter is from Z slab: hit front or back face
     * 
     * 5. Calculate normal based on which face:
     *    - Left face (t_near_x): normal = (-1, 0, 0)
     *    - Right face (t_far_x): normal = (1, 0, 0)
     *    - Bottom face (t_near_y): normal = (0, -1, 0)
     *    - Top face (t_far_y): normal = (0, 1, 0)
     *    - Back face (t_near_z): normal = (0, 0, -1)
     *    - Front face (t_far_z): normal = (0, 0, 1)
     * 
     * SPECIAL CASE - Division by zero:
     * If ray.direction.x ≈ 0, the ray is parallel to the YZ plane
     * - If origin.x is outside [min_corner.x, max_corner.x], no intersection
     * - Otherwise, set t_near_x = -infinity, t_far_x = +infinity
     * 
     * IMPLEMENTATION STEPS:
     * 
     * 1. Handle X axis:
     *    - Check if direction.x is nearly zero
     *    - Compute t_near_x and t_far_x
     *    - Swap if necessary
     * 
     * 2. Handle Y axis (same as X)
     * 
     * 3. Handle Z axis (same as X)
     * 
     * 4. Compute t_enter and t_exit
     * 
     * 5. Check intersection validity
     * 
     * 6. Determine hit face and compute normal
     * 
     * 7. Fill HitRecord:
     *    record.t = t_enter (or t_exit if ray starts inside)
     *    record.point = ray.at(record.t)
     *    record.set_face_normal(ray, computed_normal)
     *    record.material = material
     * 
     * 8. Return true
     * 
     * HINTS:
     * - Use std::swap() or write your own swap
     * - Use std::max() for t_enter, std::min() for t_exit
     * - Use epsilon ≈ 1e-8 for zero checks
     * - Use -std::numeric_limits<float>::infinity() and +infinity for parallel cases
     * - Track which axis gave t_enter to determine which face was hit
     * 
     * SIMPLIFIED APPROACH (for learning):
     * You can start by assuming ray.direction components are never zero,
     * then add special case handling later.
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        // YOUR CODE HERE
        
        // Step 1: Compute t values for X slab
        
        // Step 2: Compute t values for Y slab
        
        // Step 3: Compute t values for Z slab
        
        // Step 4: Find overall t_enter and t_exit
        
        // Step 5: Check intersection validity
        
        // Step 6: Determine which face was hit
        
        // Step 7: Compute normal for that face
        
        // Step 8: Fill HitRecord
        
        // Step 9: Return true
        
        return false; // Replace this
    }
};

/**
 * ===================================================================================
 * SLAB METHOD - VISUAL INTUITION
 * ===================================================================================
 * 
 * Imagine the box as three pairs of parallel planes:
 * 
 * X slab: Two vertical planes at x = min and x = max
 * Y slab: Two horizontal planes at y = min and y = max
 * Z slab: Two planes at z = min and z = max
 * 
 * A ray intersects the box if it's inside all three slabs at the same time.
 * 
 * Think of it as three windows:
 * - Ray enters each window at different times (t_near)
 * - Ray exits each window at different times (t_far)
 * - Ray is inside all windows from max(t_near) to min(t_far)
 * - If this range is valid (enter < exit), we have an intersection!
 * 
 * ===================================================================================
 * WHY AXIS-ALIGNED BOXES ARE USEFUL
 * ===================================================================================
 * 
 * 1. BOUNDING VOLUME HIERARCHIES (BVH):
 *    - Wrap complex objects in AABBs
 *    - Create tree structure of bounding boxes
 *    - Test cheap box intersection before expensive object intersection
 *    - Massive performance gain for complex scenes
 * 
 * 2. SPATIAL PARTITIONING:
 *    - Divide scene into grid of boxes
 *    - Only test objects in boxes the ray passes through
 *    - Used in kd-trees and octrees
 * 
 * 3. FRUSTUM CULLING:
 *    - Test if objects are visible to camera
 *    - Reject entire groups of objects efficiently
 * 
 * 4. SIMPLE GEOMETRIC PRIMITIVE:
 *    - Rooms, buildings, Minecraft-like worlds
 *    - Collision detection
 *    - Level geometry
 * 
 * ===================================================================================
 * OPTIMIZATION TRICKS
 * ===================================================================================
 * 
 * 1. Precompute inv_direction:
 *    inv_dir = 1.0 / ray.direction (component-wise)
 *    Then: t = (corner - origin) * inv_dir
 *    Avoids division in the loop
 * 
 * 2. Integer comparison trick:
 *    Use sign bits to determine which corner to use
 *    Branchless computation of min/max
 * 
 * 3. SIMD optimization:
 *    Process X, Y, Z simultaneously with vector operations
 *    Modern CPUs can do this very efficiently
 * 
 * 4. Early exit:
 *    As soon as you know t_enter > t_exit, return false
 *    No need to check remaining axes
 * 
 * ===================================================================================
 * ORIENTED BOUNDING BOXES (OBB)
 * ===================================================================================
 * 
 * For rotated boxes, you'd need a different approach:
 * - Store orientation (rotation matrix or quaternion)
 * - Transform ray into box's local space
 * - Do AABB test in local space
 * - Transform result back to world space
 * 
 * Or use the Separating Axis Theorem (SAT)
 * 
 * ===================================================================================
 * TESTING IDEAS
 * ===================================================================================
 * 
 * 1. Unit cube at origin:
 *    Box(vec3(-0.5, -0.5, -0.5), vec3(0.5, 0.5, 0.5), material)
 * 
 * 2. Ground box (like a floor):
 *    Box(vec3(-10, -0.5, -10), vec3(10, 0, 10), material)
 * 
 * 3. Edge cases to test:
 *    - Ray origin inside box
 *    - Ray parallel to one or more axes
 *    - Ray hitting corner (multiple faces)
 *    - Ray hitting edge (two faces)
 *    - Grazing angles
 * 
 * 4. Visual debugging:
 *    - Color each face differently to verify normal calculation
 *    - Print which face is hit for test rays
 * 
 * ===================================================================================
 * ADVANCED EXTENSIONS
 * ===================================================================================
 * 
 * 1. Rounded boxes:
 *    - Box with spheres at corners
 *    - Cylinders along edges
 *    - Smoother appearance
 * 
 * 2. Constructive Solid Geometry (CSG):
 *    - Union, intersection, subtraction of boxes
 *    - Create complex shapes from simple primitives
 * 
 * 3. Texture mapping:
 *    - Map textures to each face
 *    - Use hit point to determine UV coordinates
 *    - Different texture on each face (like a die)
 * 
 * 4. Subdivision surfaces:
 *    - Start with box, subdivide faces
 *    - Smooth result to get rounded shapes
 * 
 * ===================================================================================
 */
