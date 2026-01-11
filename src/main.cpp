#include <SDL2/SDL.h>
#include <glm/glm.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>

#include "Ray.h"
#include "Sphere.h"

// ========== CONFIGURATION ==========

/**
 * @brief Screen/Image dimensions
 */
const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;

/**
 * @brief Aspect ratio for camera calculations
 */
const float ASPECT_RATIO = static_cast<float>(SCREEN_WIDTH) / SCREEN_HEIGHT;

// ========== COLOR UTILITY FUNCTIONS ==========

/**
 * @brief Convert color from [0, 1] float range to [0, 255] integer range for SDL
 * @param color RGB color in [0, 1] range
 * @return RGB color scaled to [0, 255] range
 */
glm::ivec3 color_to_rgb(const glm::vec3& color) {
    return glm::ivec3(
        static_cast<int>(255.999f * glm::clamp(color.r, 0.0f, 1.0f)),
        static_cast<int>(255.999f * glm::clamp(color.g, 0.0f, 1.0f)),
        static_cast<int>(255.999f * glm::clamp(color.b, 0.0f, 1.0f))
    );
}

/**
 * @brief Set a pixel in the SDL surface
 * @param surface SDL surface to draw to
 * @param x Pixel x-coordinate
 * @param y Pixel y-coordinate
 * @param color RGB color in [0, 1] range
 */
void set_pixel(SDL_Surface* surface, int x, int y, const glm::vec3& color) {
    if (x < 0 || x >= surface->w || y < 0 || y >= surface->h) return;
    
    glm::ivec3 rgb = color_to_rgb(color);
    Uint32 pixel = SDL_MapRGB(surface->format, rgb.r, rgb.g, rgb.b);
    
    Uint32* pixels = (Uint32*)surface->pixels;
    pixels[y * surface->w + x] = pixel;
}

// ========== RAY TRACING CORE FUNCTIONS ==========

/**
 * @brief The Color Function - Heart of the ray tracer
 *
 * This function determines what color a ray "sees" when cast into the scene.
 *
 * Algorithm:
 * 1. Test if ray intersects any object in the scene
 * 2. If hit:
 *    a. Find the closest intersection point
 *    b. Calculate the surface normal at that point
 *    c. Use the normal to determine shading/color
 * 3. If no hit:
 *    a. Return background color (typically a sky gradient)
 *
 * IMPLEMENTATION DETAILS:
 *
 * Closest-Hit Search:
 * We iterate through all spheres, tracking the closest intersection found so far.
 * Each intersection test uses t_max = closest_t to ensure we only accept hits
 * closer than what we've already found. This is an O(n) search for n spheres.
 *
 * Normal-Based Coloring:
 * For visualization, we convert surface normals (range [-1, 1]) to colors (range [0, 1])
 * using the formula: color = 0.5 * (normal + 1.0)
 * This creates a visually informative representation where:
 * - Red channel: X-axis orientation
 * - Green channel: Y-axis orientation
 * - Blue channel: Z-axis orientation
 *
 * Background Gradient:
 * When no intersection is found, we create a blue-to-white vertical gradient
 * based on the ray's Y direction, simulating a simple sky.
 *
 * @param ray The ray being traced through the scene
 * @param spheres Vector of all spheres in the scene
 * @return The color that this ray "sees"
 */
glm::vec3 trace_ray(const Ray& ray, const std::vector<Sphere>& spheres) {
    // Track the closest intersection found
    float closest_t = std::numeric_limits<float>::max();
    const Sphere* hit_sphere = nullptr;
  
    // Test intersection with each sphere, keeping track of the closest hit
    for (const auto& sphere: spheres) {
        float current_t = closest_t;
        if (sphere.intersect(ray, 0.001f, closest_t, current_t)) {
            hit_sphere = &sphere;
            
            if (current_t < closest_t) {
                closest_t = current_t;
            }
        }
    }

    // If we hit a sphere, color based on surface normal
    if (hit_sphere) {
        glm::vec3 hit_point = ray.at(closest_t);
        glm::vec3 normal = hit_sphere->normal_at(hit_point);
        // Map normal from [-1, 1] to color [0, 1]
        glm::vec3 color = 0.5f * (normal + glm::vec3(1.0f));
        return color;
    }

    // No hit - return background gradient (blue to white)
    glm::vec3 unit_direction = glm::normalize(ray.direction);
    float t = 0.5f * (unit_direction.y + 1.0f);
    return (1.0f - t) * glm::vec3(1.0f, 1.0f, 1.0f) + t * glm::vec3(0.5f, 0.7f, 1.0f);
}

// ========== CAMERA & RAY GENERATION ==========

/**
 * @brief Camera structure to generate rays for each pixel
 * 
 * In ray tracing, the camera defines:
 * - Where we're looking from (position)
 * - What we're looking at (target)
 * - The field of view
 * - The image plane dimensions
 */
struct Camera {
    glm::vec3 origin;           // Camera position
    glm::vec3 lower_left_corner; // Bottom-left corner of the image plane
    glm::vec3 horizontal;        // Horizontal extent of the image plane
    glm::vec3 vertical;          // Vertical extent of the image plane
    
    /**
     * @brief Initialize camera with default settings
     * 
     * Default camera setup:
     * - Position: (0, 0, 0)
     * - Looking at: -Z direction (into the screen)
     * - Image plane: 2 units tall, aspect_ratio * 2 units wide
     * - Distance to image plane: 1 unit (focal length)
     * 
     * Coordinate system (right-handed):
     * - X-axis: Right
     * - Y-axis: Up
     * - Z-axis: Out of screen (towards camera)
     * - Looking direction: -Z (into screen)
     */
    Camera() {
        float viewport_height = 2.0f;
        float viewport_width = ASPECT_RATIO * viewport_height;
        float focal_length = 1.0f;
        
        origin = glm::vec3(0.0f, 0.0f, 0.0f);
        horizontal = glm::vec3(viewport_width, 0.0f, 0.0f);
        vertical = glm::vec3(0.0f, viewport_height, 0.0f);
        lower_left_corner = origin 
                          - horizontal / 2.0f 
                          - vertical / 2.0f 
                          - glm::vec3(0.0f, 0.0f, focal_length);
    }
    
    /**
     * @brief Generate a ray for a given pixel coordinate
     * @param u Horizontal coordinate in [0, 1] (0 = left, 1 = right)
     * @param v Vertical coordinate in [0, 1] (0 = bottom, 1 = top)
     * @return Ray from camera through the (u, v) point on the image plane
     *
     * IMPLEMENTATION:
     * The function constructs a ray from the camera origin through a point on
     * the virtual image plane. The (u, v) coordinates specify which point on
     * the plane to aim at, allowing us to generate one ray per pixel.
     *
     * The point on the image plane is calculated as:
     *   P = lower_left_corner + u*horizontal + v*vertical
     *
     * This interpolates across the image plane:
     * - At (0, 0): bottom-left corner
     * - At (1, 0): bottom-right corner
     * - At (0, 1): top-left corner
     * - At (1, 1): top-right corner
     *
     * The ray direction is from the camera origin to this point on the plane.
     * Note: The direction is not normalized, which is acceptable for ray tracing.
     */
    Ray get_ray(float u, float v) const {
        glm::vec3 direction = lower_left_corner + u * horizontal + v * vertical - origin;
        return Ray(origin, direction);
    }
};

// ========== SCENE SETUP ==========

/**
 * @brief Create the scene with spheres
 * @return Vector of spheres in the scene
 *
 * SCENE SETUP:
 * This function initializes the scene with one or more spheres.
 * Each sphere is defined by its center position, radius, and color.
 *
 * Current scene:
 * - A single red sphere centered at (0, 0, -1) with radius 0.5
 * - The z=-1 position places it 1 unit in front of the camera
 *
 * To extend the scene, you can add:
 * - Ground sphere (large sphere below to act as floor)
 * - Multiple colored spheres at different positions
 * - Different sized spheres
 *
 * Example:
 * spheres.push_back(Sphere(glm::vec3(1.0f, 0.0f, -1.5f), 0.3f, glm::vec3(0.3f, 1.0f, 0.3f)));
 */
std::vector<Sphere> create_scene() {
    std::vector<Sphere> spheres;
    
    // Central red sphere
    spheres.push_back(Sphere(
        glm::vec3(0.0f, 0.0f, -1.0f),  // Center position
        0.5f,                           // Radius
        glm::vec3(1.0f, 0.3f, 0.5f)    // Color (reddish)
    ));
    
    return spheres;
}

// ========== MAIN RENDERING LOOP ==========

/**
 * @brief Render the scene to the SDL surface
 * @param surface SDL surface to render to
 * @param camera Camera to render from
 * @param spheres Scene objects
 * 
 * This function loops through every pixel and:
 * 1. Calculates the ray for that pixel
 * 2. Traces the ray through the scene
 * 3. Sets the pixel color based on what the ray sees
 */
void render(SDL_Surface* surface, const Camera& camera, const std::vector<Sphere>& spheres) {
    std::cout << "Rendering " << SCREEN_WIDTH << "x" << SCREEN_HEIGHT << " image..." << std::endl;
    
    // Lock surface for direct pixel access
    SDL_LockSurface(surface);
    
    // Loop through each pixel
    for (int j = 0; j < SCREEN_HEIGHT; ++j) {
        // Progress indicator every 50 scanlines
        if (j % 50 == 0) {
            std::cout << "Scanline " << j << " / " << SCREEN_HEIGHT << std::endl;
        }
        
        for (int i = 0; i < SCREEN_WIDTH; ++i) {
            // Calculate normalized coordinates (u, v) in [0, 1] range
            // Note: We flip v coordinate because SDL has (0,0) at top-left,
            // but our camera expects (0,0) at bottom-left
            float u = static_cast<float>(i) / (SCREEN_WIDTH - 1);
            float v = static_cast<float>(SCREEN_HEIGHT - 1 - j) / (SCREEN_HEIGHT - 1);
            
            // Generate camera ray through this pixel
            Ray ray = camera.get_ray(u, v);
            
            // Trace the ray to determine pixel color
            glm::vec3 color = trace_ray(ray, spheres);
            
            // Set the pixel color in the SDL surface
            set_pixel(surface, i, j, color);
        }
    }
    
    SDL_UnlockSurface(surface);
    std::cout << "Rendering complete!" << std::endl;
}

// ========== MAIN FUNCTION ==========

/**
 * @brief Main entry point - Sets up SDL window and runs the ray tracer
 */
int main(int argc, char* argv[]) {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    // Create window
    SDL_Window* window = SDL_CreateWindow(
        "CPU Ray Tracer",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    
    if (!window) {
        std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }
    
    // Get window surface
    SDL_Surface* surface = SDL_GetWindowSurface(window);
    
    // Setup camera and scene
    Camera camera;
    std::vector<Sphere> spheres = create_scene();
    
    // Render the scene
    render(surface, camera, spheres);
    
    // Update window to show rendered image
    SDL_UpdateWindowSurface(window);
    
    // Main event loop
    bool running = true;
    SDL_Event event;
    
    std::cout << "\nWindow opened. Press ESC or close window to exit." << std::endl;
    
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
            }
        }
        
        // Small delay to prevent busy waiting
        SDL_Delay(16); // ~60 FPS
    }
    
    // Cleanup
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    return 0;
}

/**
 * ===================================================================================
 * EXTENSIBILITY AND NEXT STEPS:
 * ===================================================================================
 *
 * This implementation provides a solid foundation for a ray tracer. Here are some
 * directions you can take to extend it:
 *
 * 1. SCENE COMPLEXITY:
 *    - Add more spheres with different colors and positions
 *    - Create a large ground sphere to act as a floor
 *    - Experiment with camera position and focal length
 *    - Add other geometric primitives (planes, triangles, boxes)
 *
 * 2. LIGHTING AND SHADING:
 *    - Implement Lambert diffuse shading (dot product with light direction)
 *    - Add point lights and directional lights
 *    - Implement Phong or Blinn-Phong specular highlights
 *    - Add ambient lighting for better visibility
 *
 * 3. SHADOWS:
 *    - Cast shadow rays from hit points to light sources
 *    - Check if shadow rays intersect any objects
 *    - Implement soft shadows with area lights
 *
 * 4. REFLECTIONS AND REFRACTION:
 *    - Add recursive ray tracing for mirror reflections
 *    - Implement Snell's law for glass refraction
 *    - Support different material types (diffuse, metal, glass)
 *
 * 5. IMAGE QUALITY:
 *    - Add anti-aliasing by sampling multiple rays per pixel
 *    - Implement gamma correction for better color representation
 *    - Add depth of field with camera aperture simulation
 *
 * 6. PERFORMANCE OPTIMIZATION:
 *    - Parallelize rendering with std::thread or OpenMP
 *    - Implement bounding volume hierarchy (BVH) for faster intersection tests
 *    - Use SIMD instructions via GLM for vector operations
 *    - Progressive rendering with early preview
 *
 * ===================================================================================
 * KEY CONCEPTS IMPLEMENTED:
 * ===================================================================================
 *
 * ✓ Vector Math: GLM handles addition, subtraction, dot product, normalization
 * ✓ Ray Equation: P(t) = origin + t * direction
 * ✓ Ray-Sphere Intersection: Quadratic equation solving with discriminant
 * ✓ Surface Normals: Perpendicular vectors computed from sphere geometry
 * ✓ Camera Model: Image plane, viewport, and perspective projection
 * ✓ Color Mapping: Normal-to-RGB and gradient backgrounds
 * ✓ Unit Testing: Comprehensive test suite for core functionality
 *
 * ===================================================================================
 */
