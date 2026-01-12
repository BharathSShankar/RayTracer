#include <SDL2/SDL.h>
#include <glm/glm.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <memory>

// Include new architecture headers
#include "Ray.h"
#include "Hittable.h"
#include "Material.h"
#include "Sphere.h"
#include "Plane.h"
#include "Triangle.h"
#include "Box.h"
#include "Scene.h"
#include "Camera.h"

// ========== CONFIGURATION ==========

const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const float ASPECT_RATIO = static_cast<float>(SCREEN_WIDTH) / SCREEN_HEIGHT;

// ========== COLOR UTILITY FUNCTIONS ==========

glm::ivec3 color_to_rgb(const glm::vec3& color) {
    return glm::ivec3(
        static_cast<int>(255.999f * glm::clamp(color.r, 0.0f, 1.0f)),
        static_cast<int>(255.999f * glm::clamp(color.g, 0.0f, 1.0f)),
        static_cast<int>(255.999f * glm::clamp(color.b, 0.0f, 1.0f))
    );
}

void set_pixel(SDL_Surface* surface, int x, int y, const glm::vec3& color) {
    if (x < 0 || x >= surface->w || y < 0 || y >= surface->h) return;
    
    glm::ivec3 rgb = color_to_rgb(color);
    Uint32 pixel = SDL_MapRGB(surface->format, rgb.r, rgb.g, rgb.b);
    
    Uint32* pixels = (Uint32*)surface->pixels;
    pixels[y * surface->w + x] = pixel;
}

// ========== RAY TRACING CORE FUNCTIONS ==========

/**
 * @brief The Color Function - Now using polymorphic architecture
 * 
 * TODO: Update this function to use the new Hittable interface
 * 
 * CHANGES FROM OLD VERSION:
 * - Instead of std::vector<Sphere>, use Scene object
 * - Instead of sphere.intersect(), use scene.hit()
 * - scene.hit() returns a HitRecord with all intersection info
 * - For now, still use normal-based coloring for visualization
 * 
 * TASK:
 * 1. Change parameter from std::vector<Sphere>& to const Scene&
 * 2. Call scene.hit(ray, t_min, t_max, record)
 * 3. If hit, extract normal from record and use for coloring
 * 4. If no hit, return background gradient
 * 
 * IMPLEMENTATION OUTLINE:
 * 
 *   glm::vec3 trace_ray(const Ray& ray, const Scene& scene) {
 *       HitRecord record;
 *       
 *       if (scene.hit(ray, 0.001f, infinity, record)) {
 *           // Hit something! Use normal for color
 *           return 0.5f * (record.normal + glm::vec3(1.0f));
 *       }
 *       
 *       // No hit - return sky gradient
 *       glm::vec3 unit_direction = glm::normalize(ray.direction);
 *       float t = 0.5f * (unit_direction.y + 1.0f);
 *       return (1.0f - t) * glm::vec3(1.0f) + t * glm::vec3(0.5f, 0.7f, 1.0f);
 *   }
 * 
 * LATER: You'll add material-based shading and recursive ray tracing here
 */
glm::vec3 trace_ray(const Ray& ray, const Scene& scene) {
    // YOUR CODE HERE
    // For now, just visualize normals (like before)
    // Later, you'll add material scattering and recursive rays
    HitRecord record;
    if (scene.hit(ray, 0.001f, std::numeric_limits<float>::infinity(), record)) {
        return 0.5f * (record.normal + glm::vec3(1.0f));
    }
    // Placeholder: return background
    glm::vec3 unit_direction = glm::normalize(ray.direction);
    float t = 0.5f * (unit_direction.y + 1.0f);
    return (1.0f - t) * glm::vec3(1.0f, 1.0f, 1.0f) + t * glm::vec3(0.5f, 0.7f, 1.0f);
}

// ========== SCENE SETUP ==========

/**
 * @brief Create a sample scene with multiple objects
 * 
 * TODO: Implement this function to create an interesting scene
 * 
 * TASK:
 * Create a scene demonstrating the new architecture with:
 * 1. Multiple spheres of different sizes and colors
 * 2. A large ground sphere or plane
 * 3. (Optional) Experiment with other primitives
 * 
 * EXAMPLE SCENE CONSTRUCTION:
 * 
 *   Scene create_scene() {
 *       Scene scene;
 *       
 *       // Create materials (for now, just use simple placeholders)
 *       // Later you'll implement actual Material classes
 *       auto red_material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.3f, 0.3f));
 *       auto blue_material = std::make_shared<Lambertian>(glm::vec3(0.3f, 0.3f, 1.0f));
 *       auto green_material = std::make_shared<Lambertian>(glm::vec3(0.3f, 1.0f, 0.3f));
 *       
 *       // Add spheres
 *       scene.add(std::make_shared<Sphere>(
 *           glm::vec3(0.0f, 0.0f, -1.0f),     // Center
 *           0.5f,                              // Radius
 *           red_material                       // Material
 *       ));
 *       
 *       scene.add(std::make_shared<Sphere>(
 *           glm::vec3(1.0f, 0.0f, -1.0f),
 *           0.3f,
 *           blue_material
 *       ));
 *       
 *       scene.add(std::make_shared<Sphere>(
 *           glm::vec3(-1.0f, 0.0f, -1.0f),
 *           0.3f,
 *           green_material
 *       ));
 *       
 *       // Add ground - large sphere or plane
 *       // Option 1: Giant sphere as ground
 *       scene.add(std::make_shared<Sphere>(
 *           glm::vec3(0.0f, -100.5f, -1.0f),  // Far below
 *           100.0f,                            // Huge radius
 *           green_material                     // Ground color
 *       ));
 *       
 *       // Option 2: Infinite plane as ground (uncomment to use)
 *       // scene.add(std::make_shared<Plane>(
 *       //     glm::vec3(0.0f, -0.5f, 0.0f),   // Point on plane
 *       //     glm::vec3(0.0f, 1.0f, 0.0f),    // Normal (pointing up)
 *       //     green_material                   // Ground color
 *       // ));
 *       
 *       return scene;
 *   }
 * 
 * CREATIVE IDEAS:
 * - Create a "solar system" with orbiting spheres
 * - Build a simple room with planes as walls
 * - Create a pyramid from triangles
 * - Make a Minecraft-style landscape with boxes
 * - Random sphere field for stress testing
 * 
 * IMPORTANT NOTES:
 * - Materials won't work until you implement the Material classes!
 * - For now, you'll only see normal-based coloring
 * - Z-axis: negative values are in front of camera
 * - Y-axis: positive is up
 * - X-axis: positive is right
 */
Scene create_scene() {
    Scene scene;
    
    // YOUR CODE HERE
    // Create materials
    // Add objects to the scene
    // Be creative! Try different primitives
    
    // For now, add at least one sphere so something renders
    // (You'll need to implement Sphere::hit() first!)
    scene.add(std::make_shared<Sphere>(
        glm::vec3(0.0f, 0.0f, -1.0f), // Center
        0.5f,                        // Radius
        nullptr                      // Placeholder material
    ));
    return scene;
}

// ========== RENDERING ==========

void render(SDL_Surface* surface, const Camera& camera, const Scene& scene) {
    std::cout << "Rendering " << SCREEN_WIDTH << "x" << SCREEN_HEIGHT << " image..." << std::endl;
    
    SDL_LockSurface(surface);
    
    for (int j = 0; j < SCREEN_HEIGHT; ++j) {
        if (j % 50 == 0) {
            std::cout << "Scanline " << j << " / " << SCREEN_HEIGHT << std::endl;
        }
        
        for (int i = 0; i < SCREEN_WIDTH; ++i) {
            // Normalized coordinates [0, 1]
            float u = static_cast<float>(i) / (SCREEN_WIDTH - 1);
            float v = static_cast<float>(SCREEN_HEIGHT - 1 - j) / (SCREEN_HEIGHT - 1);
            
            // Generate ray through this pixel
            Ray ray = camera.get_ray(u, v);
            
            // Trace ray to get color
            glm::vec3 color = trace_ray(ray, scene);
            
            // Set pixel
            set_pixel(surface, i, j, color);
        }
    }
    
    SDL_UnlockSurface(surface);
    std::cout << "Rendering complete!" << std::endl;
}

// ========== MAIN FUNCTION ==========

int main(int argc, char* argv[]) {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    // Create window
    SDL_Window* window = SDL_CreateWindow(
        "CPU Ray Tracer - Enhanced Architecture",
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
    
    SDL_Surface* surface = SDL_GetWindowSurface(window);
    
    /**
     * TODO: Create camera with configurable parameters
     * 
     * TASK:
     * Experiment with different camera positions and settings
     * 
     * EXAMPLES:
     * 
     * Default camera (looking at origin from front):
     *   Camera camera(
     *       glm::vec3(0.0f, 0.0f, 0.0f),    // Position
     *       glm::vec3(0.0f, 0.0f, -1.0f),   // Look at
     *       glm::vec3(0.0f, 1.0f, 0.0f),    // Up direction
     *       90.0f,                           // Vertical FOV
     *       ASPECT_RATIO                     // Aspect ratio
     *   );
     * 
     * Bird's eye view:
     *   Camera camera(
     *       glm::vec3(0.0f, 5.0f, 0.0f),    // High above scene
     *       glm::vec3(0.0f, 0.0f, -1.0f),   // Looking down and forward
     *       glm::vec3(0.0f, 0.0f, -1.0f),   // -Z is up for this camera
     *       60.0f,
     *       ASPECT_RATIO
     *   );
     * 
     * Angled view:
     *   Camera camera(
     *       glm::vec3(-2.0f, 2.0f, 1.0f),   // Offset position
     *       glm::vec3(0.0f, 0.0f, -1.0f),   // Looking at scene
     *       glm::vec3(0.0f, 1.0f, 0.0f),    // Y is up
     *       60.0f,
     *       ASPECT_RATIO
     *   );
     * 
     * Try different FOV values:
     * - 20-30°: Telephoto (compressed perspective)
     * - 45-60°: Normal (natural perspective)
     * - 90-120°: Wide angle (exaggerated perspective)
     */
    
    // Default simple camera (update this!)
    //Camera camera(
    //    glm::vec3(0.0f, 0.0f, 0.0f),     // Camera position
    //    glm::vec3(0.0f, 0.0f, -1.0f),    // Look at point
    //    glm::vec3(0.0f, 1.0f, 0.0f),     // Up vector
    //    90.0f,                            // Vertical FOV in degrees
    //    ASPECT_RATIO                      // Aspect ratio
    //);
    
    Camera camera(
        glm::vec3(-2.0f, 2.0f, 1.0f),    // Offset position
        glm::vec3(0.0f, 0.0f, -1.0f),   // Looking at Scene
        glm::vec3(0.0f, 1.0f, 0.0f),   // Y is up
        60.0f,
        ASPECT_RATIO
    );

    // Create scene
    Scene scene = create_scene();
    
    // Render
    render(surface, camera, scene);
    
    // Update window
    SDL_UpdateWindowSurface(window);
    
    // Event loop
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
        
        SDL_Delay(16);
    }
    
    // Cleanup
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    return 0;
}


