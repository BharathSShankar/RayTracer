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
 * For this basic implementation:
 * - We'll use the normal vector to create a simple colored visualization
 * - Normal vectors have components in range [-1, 1]
 * - We'll map them to color range [0, 1] for display
 * 
 * @param ray The ray being traced through the scene
 * @param spheres Vector of all spheres in the scene
 * @return The color that this ray "sees"
 * 
 * TODO: Implement this function
 * Steps:
 * 1. Initialize closest_t to a large value (std::numeric_limits<float>::max())
 * 2. Initialize hit_sphere pointer to nullptr
 * 3. Loop through all spheres:
 *    a. Test intersection with each sphere (use sphere.intersect())
 *    b. Valid range: t_min = 0.001, t_max = closest_t
 *    c. If hit and t < closest_t, update closest_t and hit_sphere
 * 4. If hit_sphere is not nullptr:
 *    a. Calculate hit point: ray.at(closest_t)
 *    b. Calculate normal: hit_sphere->normal_at(hit_point)
 *    c. Convert normal from [-1, 1] to color [0, 1]: color = 0.5 * (normal + 1.0)
 *    d. Return the color
 * 5. If no hit, return background color:
 *    a. Calculate unit direction: glm::normalize(ray.direction)
 *    b. Create gradient: t = 0.5 * (unit_direction.y + 1.0)
 *    c. Return blend: (1.0 - t) * white + t * blue
 *       white = glm::vec3(1.0, 1.0, 1.0)
 *       blue = glm::vec3(0.5, 0.7, 1.0)
 */
glm::vec3 trace_ray(const Ray& ray, const std::vector<Sphere>& spheres) {
    // TODO: Implement ray tracing logic
    
    // Placeholder: Return a simple background gradient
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
     * The ray starts at the camera origin and goes through a point on the
     * image plane determined by u and v coordinates.
     * 
     * TODO: Implement this function
     * Hint: 
     * - Point on image plane = lower_left_corner + u*horizontal + v*vertical
     * - Ray direction = point - origin
     * - Return Ray(origin, direction)
     */
    Ray get_ray(float u, float v) const {
        // TODO: Calculate ray from camera through (u, v) on image plane
        return Ray(origin, glm::vec3(0.0f, 0.0f, -1.0f)); // Placeholder
    }
};

// ========== SCENE SETUP ==========

/**
 * @brief Create the scene with spheres
 * @return Vector of spheres in the scene
 * 
 * TODO: Add more spheres to create an interesting scene
 * Try different positions, sizes, and colors!
 */
std::vector<Sphere> create_scene() {
    std::vector<Sphere> spheres;
    
    // Example sphere in the center
    spheres.push_back(Sphere(
        glm::vec3(0.0f, 0.0f, -1.0f),  // Center position
        0.5f,                           // Radius
        glm::vec3(1.0f, 0.3f, 0.3f)    // Color (reddish)
    ));
    
    // TODO: Add more spheres
    // Example ideas:
    // - Ground sphere (large sphere below to act as floor)
    // - Multiple colored spheres at different positions
    // - Different sized spheres
    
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
        // Progress indicator
        if (j % 50 == 0) {
            std::cout << "Scanline " << j << " / " << SCREEN_HEIGHT << std::endl;
        }
        
        for (int i = 0; i < SCREEN_WIDTH; ++i) {
            // TODO: Calculate u and v coordinates
            // u should go from 0 to 1 as i goes from 0 to SCREEN_WIDTH
            // v should go from 0 to 1 as j goes from 0 to SCREEN_HEIGHT
            // Note: SDL has (0, 0) at top-left, but we want (0, 0) at bottom-left
            // Hint: u = i / (SCREEN_WIDTH - 1), v = (SCREEN_HEIGHT - 1 - j) / (SCREEN_HEIGHT - 1)
            
            float u = static_cast<float>(i) / (SCREEN_WIDTH - 1);
            float v = static_cast<float>(SCREEN_HEIGHT - 1 - j) / (SCREEN_HEIGHT - 1);
            
            // TODO: Generate ray for this pixel using camera.get_ray(u, v)
            Ray ray = camera.get_ray(u, v);
            
            // TODO: Trace the ray to get the color
            glm::vec3 color = trace_ray(ray, spheres);
            
            // Set the pixel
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
 * NEXT STEPS / TODO LIST:
 * ===================================================================================
 * 
 * 1. IMPLEMENT CORE FUNCTIONS:
 *    [ ] Ray::at() in Ray.h - Calculate point along ray
 *    [ ] Sphere::intersect() in Sphere.h - Ray-sphere intersection math
 *    [ ] Sphere::normal_at() in Sphere.h - Calculate surface normal
 *    [ ] Camera::get_ray() in this file - Generate camera rays
 *    [ ] trace_ray() in this file - Main ray tracing logic
 * 
 * 2. BUILD AND TEST:
 *    [ ] Install GLM: brew install glm
 *    [ ] Build: cd build && cmake .. && make
 *    [ ] Run: ./MyExecutable
 *    [ ] You should see a window with a gradient or sphere!
 * 
 * 3. ENHANCE THE SCENE:
 *    [ ] Add more spheres with different colors and positions
 *    [ ] Add a large ground sphere to act as a floor
 *    [ ] Experiment with camera position and focal length
 * 
 * 4. ADVANCED FEATURES (Optional):
 *    [ ] Add lighting (ambient + diffuse shading)
 *    [ ] Add shadows (shadow rays)
 *    [ ] Add reflections (recursive ray tracing)
 *    [ ] Add anti-aliasing (multiple samples per pixel)
 *    [ ] Add different materials (metal, glass, etc.)
 * 
 * 5. PERFORMANCE OPTIMIZATION:
 *    [ ] Multi-threading for parallel pixel rendering
 *    [ ] Bounding volume hierarchy (BVH) for many objects
 *    [ ] SIMD optimization with GLM
 * 
 * ===================================================================================
 * KEY CONCEPTS TO UNDERSTAND:
 * ===================================================================================
 * 
 * - Vector Math: Addition, subtraction, dot product, cross product, normalization
 * - Ray Equation: P(t) = origin + t * direction
 * - Ray-Sphere Intersection: Solving quadratic equation
 * - Surface Normals: Perpendicular vectors for shading
 * - Camera Model: Image plane, viewport, field of view
 * - Color Mapping: Converting normals/directions to RGB colors
 * 
 * ===================================================================================
 */
