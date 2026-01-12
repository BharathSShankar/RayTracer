#pragma once

#include <glm/glm.hpp>
#include "Ray.h"

/**
 * @brief Camera class - Configurable virtual camera for ray tracing
 * 
 * A camera in ray tracing defines:
 * - Position in 3D space (where we're looking from)
 * - Orientation (what direction we're looking)
 * - Field of view (how wide the view is)
 * - Aspect ratio (width vs height)
 * - Up direction (which way is "up")
 * 
 * LEARNING OBJECTIVES:
 * - Understand camera coordinate systems
 * - Learn about look-at camera model
 * - Practice vector mathematics (cross product, normalization)
 * - Understand field of view and perspective projection
 */
class Camera {
private:
    glm::vec3 origin;              // Camera position (eye point)
    glm::vec3 lower_left_corner;   // Bottom-left corner of the image plane
    glm::vec3 horizontal;          // Horizontal extent of the image plane
    glm::vec3 vertical;            // Vertical extent of the image plane
    
    // Camera coordinate system basis vectors
    glm::vec3 u, v, w;             // Right, up, and backward unit vectors
    
public:
    /**
     * @brief Construct a configurable camera
     * @param look_from Camera position (where the camera is)
     * @param look_at Point the camera is looking at
     * @param vup "Up" direction vector
     * @param vfov Vertical field of view in degrees
     * @param aspect_ratio Width / height ratio
     * 
     * TODO: Implement this constructor!
     * 
     * TASK:
     * Build a camera that can be positioned anywhere, looking at any point,
     * with configurable field of view.
     * 
     * CAMERA COORDINATE SYSTEM:
     * =========================
     * 
     * We need to build an orthonormal basis (three perpendicular unit vectors):
     * - w: Points from look_at toward look_from (opposite of view direction)
     * - u: Points to the right of the camera
     * - v: Points upward in the camera's frame
     * 
     * STEP-BY-STEP CONSTRUCTION:
     * 
     * 1. Calculate w (backward direction):
     *    w = normalize(look_from - look_at)
     *    This points from the target toward the camera (backward)
     * 
     * 2. Calculate u (right direction):
     *    u = normalize(cross(vup, w))
     *    Cross product of "up" and "backward" gives "right"
     *    This is perpendicular to both vup and w
     * 
     * 3. Calculate v (true up direction):
     *    v = cross(w, u)
     *    Already normalized because w and u are orthonormal unit vectors
     *    This gives the actual "up" direction for the camera
     * 
     * VIEWPORT CALCULATION:
     * =====================
     * 
     * The viewport is the virtual screen in the 3D world that we project onto.
     * 
     * 1. Convert vertical FOV from degrees to radians:
     *    theta = vfov * pi / 180
     * 
     * 2. Calculate viewport height:
     *    h = tan(theta / 2)
     *    viewport_height = 2.0 * h
     *    (At focal length 1, the viewport height is 2 * tan(theta/2))
     * 
     * 3. Calculate viewport width:
     *    viewport_width = aspect_ratio * viewport_height
     * 
     * 4. Calculate the vectors spanning the viewport:
     *    horizontal = viewport_width * u
     *    vertical = viewport_height * v
     * 
     * 5. Calculate lower-left corner of the viewport:
     *    focal_length = 1.0  (for now, distance to image plane)
     *    lower_left_corner = origin - horizontal/2 - vertical/2 - focal_length * w
     * 
     *    Why?
     *    - Start at camera origin
     *    - Move left by half the viewport width: - horizontal/2
     *    - Move down by half the viewport height: - vertical/2
     *    - Move forward by focal length: - focal_length * w (remember w points backward!)
     * 
     * IMPLEMENTATION:
     * 
     *   Camera(vec3 look_from, vec3 look_at, vec3 vup, float vfov, float aspect_ratio) {
     *       // Step 1: Calculate viewport dimensions
     *       float theta = vfov * M_PI / 180.0f;
     *       float h = tan(theta / 2.0f);
     *       float viewport_height = 2.0f * h;
     *       float viewport_width = aspect_ratio * viewport_height;
     *       
     *       // Step 2: Calculate camera basis vectors
     *       w = normalize(look_from - look_at);
     *       u = normalize(cross(vup, w));
     *       v = cross(w, u);
     *       
     *       // Step 3: Set camera properties
     *       origin = look_from;
     *       horizontal = viewport_width * u;
     *       vertical = viewport_height * v;
     *       
     *       float focal_length = 1.0f;
     *       lower_left_corner = origin - horizontal/2.0f - vertical/2.0f - focal_length * w;
     *   }
     * 
     * HINTS:
     * - Use glm::normalize() for normalization
     * - Use glm::cross() for cross product
     * - Use glm::tan() for tangent
     * - M_PI might be defined in <cmath>, or use 3.14159265358979323846f
     * - Remember: w points BACKWARD (from look_at to look_from)
     * 
     * UNDERSTANDING THE MATH:
     * - Field of view determines how "wide" the view is
     * - Larger FOV = wider view (fish-eye effect)
     * - Smaller FOV = narrower view (telephoto effect)
     * - Default FOV around 60-90 degrees is typical
     * - tan(θ/2) comes from the triangle formed by viewport and focal length
     * 
     * DEBUGGING:
     * - Start with look_from = (0, 0, 0), look_at = (0, 0, -1), vup = (0, 1, 0)
     * - This should give you a camera at origin looking down -Z axis
     * - Verify u, v, w are orthonormal (perpendicular unit vectors)
     * - Print them out and check: w should be (0, 0, 1), u should be (1, 0, 0), v should be (0, 1, 0)
     */
    Camera(const glm::vec3& look_from, const glm::vec3& look_at, const glm::vec3& vup,
           float vfov, float aspect_ratio) {
        // YOUR CODE HERE
        
        // Step 1: Calculate viewport dimensions
        float theta = glm::radians(vfov);
        float h = glm::tan(theta / 2.0f);
        float viewport_height = 2.0f * h;
        float viewport_width = aspect_ratio * viewport_height;

        // Step 2: Calculate camera basis vectors (u, v, w)
        w = glm::normalize(look_from - look_at);
        u = glm::normalize(glm::cross(vup, w));
        v = glm::cross(w, u);
        
        // Step 3: Calculate image plane extents
        origin = look_from;
        horizontal = viewport_width * u;
        vertical = viewport_height * v;
        float focal_length = 1.0f;
        
        // Step 4: Calculate lower-left corner
        lower_left_corner = origin - horizontal / 2.0f - vertical / 2.0f - focal_length * w;
    }
    
    /**
     * @brief Generate a ray for the given normalized screen coordinates
     * @param s Horizontal coordinate in [0, 1] (0 = left, 1 = right)
     * @param t Vertical coordinate in [0, 1] (0 = bottom, 1 = top)
     * @return Ray from camera through the (s, t) point on the image plane
     * 
     * TODO: Implement this function (it's similar to before, but simplified)
     * 
     * TASK:
     * Generate a ray from the camera origin through a point on the image plane.
     * 
     * ALGORITHM:
     * 1. Calculate the point on the image plane:
     *    point = lower_left_corner + s * horizontal + t * vertical
     * 
     * 2. Calculate ray direction from origin to that point:
     *    direction = point - origin
     * 
     * 3. Create and return the ray:
     *    return Ray(origin, direction)
     * 
     * HINT:
     * This is exactly the same as your previous get_ray() function!
     * The complicated math was in the constructor.
     */
    Ray get_ray(float s, float t) const {
        glm::vec3 point = lower_left_corner + s * horizontal + t * vertical;
        glm::vec3 direction = point - origin;
        return Ray(origin, direction);
    }
    
    /**
     * @brief Get camera position (for debugging)
     */
    glm::vec3 get_origin() const { return origin; }
    
    /**
     * @brief Get camera forward direction (for debugging)
     */
    glm::vec3 get_forward() const { return -w; }  // w points backward, so -w is forward
};

/**
 * ===================================================================================
 * CAMERA MODELS - UNDERSTANDING THE LOOK-AT CAMERA
 * ===================================================================================
 * 
 * FIXED CAMERA (old approach):
 * - Position: Always at origin
 * - Direction: Always looking down -Z
 * - Limited flexibility
 * 
 * LOOK-AT CAMERA (new approach):
 * - Position: Anywhere (look_from)
 * - Direction: Toward any point (look_at)
 * - Up vector: Defines rotation around view direction
 * - Much more flexible!
 * 
 * COORDINATE SYSTEM HANDEDNESS:
 * 
 * We use a RIGHT-HANDED coordinate system:
 * - X-axis: Right
 * - Y-axis: Up
 * - Z-axis: Toward viewer (out of screen)
 * 
 * View direction is typically -Z (into the screen).
 * 
 * The camera basis vectors (u, v, w):
 * - u: Right (cross product of up and back)
 * - v: Up (cross product of back and right)
 * - w: Back (from target to camera)
 * 
 * ===================================================================================
 * FIELD OF VIEW (FOV) EXPLAINED
 * ===================================================================================
 * 
 * The field of view is the angle of the viewing cone.
 * 
 * Smaller FOV (20-40°):
 * - Telephoto lens effect
 * - Objects appear closer
 * - Less perspective distortion
 * - Narrower view
 * 
 * Medium FOV (50-70°):
 * - Natural perspective
 * - Similar to human vision
 * - Good for general scenes
 * 
 * Larger FOV (90-120°):
 * - Wide-angle lens
 * - Fish-eye effect
 * - More perspective distortion
 * - Wider view
 * 
 * VERTICAL vs HORIZONTAL FOV:
 * - We specify VERTICAL FOV
 * - Horizontal FOV is calculated from aspect ratio
 * - This keeps the vertical view consistent across different aspect ratios
 * 
 * RELATIONSHIP TO FOCAL LENGTH:
 * tan(vfov/2) = (viewport_height/2) / focal_length
 * 
 * For focal_length = 1:
 * viewport_height = 2 * tan(vfov/2)
 * 
 * ===================================================================================
 * USAGE EXAMPLES
 * ===================================================================================
 * 
 * Example 1: Default camera looking at origin
 * 
 *   Camera camera(
 *       vec3(0, 0, 3),    // Camera position (3 units in front)
 *       vec3(0, 0, 0),    // Looking at origin
 *       vec3(0, 1, 0),    // Y is up
 *       60.0f,            // 60 degree FOV
 *       16.0f/9.0f        // Widescreen aspect ratio
 *   );
 * 
 * Example 2: Bird's eye view
 * 
 *   Camera camera(
 *       vec3(0, 10, 0),   // High above the scene
 *       vec3(0, 0, 0),    // Looking down at origin
 *       vec3(0, 0, -1),   // -Z is "up" for camera (because looking down)
 *       90.0f,            // Wide FOV
 *       1.0f              // Square image
 *   );
 * 
 * Example 3: Orbit camera (circular path around scene)
 * 
 *   float angle = current_frame * 0.01f;
 *   vec3 camera_pos(
 *       5.0f * cos(angle),
 *       2.0f,
 *       5.0f * sin(angle)
 *   );
 *   
 *   Camera camera(
 *       camera_pos,       // Orbit around scene
 *       vec3(0, 0, 0),    // Always looking at center
 *       vec3(0, 1, 0),    // Y is up
 *       45.0f,            // Medium FOV
 *       aspect_ratio
 *   );
 * 
 * Example 4: Close-up with telephoto
 * 
 *   Camera camera(
 *       vec3(0, 1, 10),   // Far from scene
 *       vec3(0, 1, 0),    // Looking at object
 *       vec3(0, 1, 0),    // Y is up
 *       20.0f,            // Narrow FOV (telephoto)
 *       aspect_ratio
 *   );
 * 
 * ===================================================================================
 * ADVANCED CAMERA FEATURES TO EXPLORE
 * ===================================================================================
 * 
 * 1. DEPTH OF FIELD (Defocus Blur):
 *    - Add lens radius parameter
 *    - Randomly offset ray origin within lens aperture
 *    - Focus at specific distance
 *    - Creates realistic blur for out-of-focus objects
 * 
 * 2. MOTION BLUR:
 *    - Add time parameters to camera
 *    - Generate rays at random times
 *    - Interpolate camera position for moving camera
 *    - Blur moving objects
 * 
 * 3. ORTHOGRAPHIC PROJECTION:
 *    - All rays parallel (no perspective)
 *    - Good for technical/architectural drawings
 *    - Remove perspective distortion
 * 
 * 4. CAMERA ANIMATION:
 *    - Interpolate between key frames
 *    - Smooth camera paths (Catmull-Rom splines)
 *    - Look-at target animation
 * 
 * 5. CAMERA SHAKE:
 *    - Add random offsets to position
 *    - Add random rotations
 *    - Create dynamic feel
 * 
 * ===================================================================================
 * COMMON MISTAKES AND HOW TO AVOID THEM
 * ===================================================================================
 * 
 * MISTAKE 1: Wrong cross product order
 * - Cross product is NOT commutative: a × b ≠ b × a
 * - Use right-hand rule to verify direction
 * - u = cross(vup, w), not cross(w, vup)
 * 
 * MISTAKE 2: Not normalizing vectors
 * - Basis vectors MUST be unit length
 * - Use normalize() on w and u
 * - v is already normalized if w and u are
 * 
 * MISTAKE 3: Parallel vup and view direction
 * - If vup is parallel to (look_from - look_at), cross product is zero
 * - Choose vup perpendicular to view direction
 * - Common: vup = (0, 1, 0) works unless looking straight up/down
 * 
 * MISTAKE 4: FOV in radians instead of degrees
 * - Convert degrees to radians: θ_rad = θ_deg * π / 180
 * - Most users think in degrees, so accept degrees
 * 
 * MISTAKE 5: Wrong w direction
 * - w points FROM look_at TO look_from (backward)
 * - This is standard convention in graphics
 * - Forward direction is -w
 * 
 * ===================================================================================
 */
