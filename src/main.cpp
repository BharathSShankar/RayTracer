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
 * @brief Trace a ray through the scene and return its color
 *
 * Currently visualizes surface normals by converting them to RGB colors.
 * Phase 3 will add material-based shading and recursive ray tracing.
 */
glm::vec3 trace_ray(const Ray& ray, const Scene& scene) {
    HitRecord record;
    
    if (scene.hit(ray, 0.001f, std::numeric_limits<float>::infinity(), record)) {
        // Visualize normal as color (Phase 1-2 approach)
        return 0.5f * (record.normal + glm::vec3(1.0f));
    }
    
    // Sky gradient background
    glm::vec3 unit_direction = glm::normalize(ray.direction);
    float t = 0.5f * (unit_direction.y + 1.0f);
    return (1.0f - t) * glm::vec3(1.0f, 1.0f, 1.0f) + t * glm::vec3(0.5f, 0.7f, 1.0f);
}

// ========== SCENE COMPOSITION EXAMPLES ==========

/**
 * @brief Scene 1: Basic primitives showcase
 * Demonstrates spheres, plane, and basic layout
 */
Scene create_basic_scene() {
    Scene scene;
    
    // Placeholder materials (materials won't actually work until Phase 3)
    auto material = nullptr;
    
    // Three spheres at different positions
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, material));
    scene.add(std::make_shared<Sphere>(glm::vec3(-1.2f, 0.3f, -2.5f), 0.4f, material));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.0f, -0.2f, -2.0f), 0.3f, material));
    
    // Ground plane
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        material
    ));
    
    return scene;
}

/**
 * @brief Scene 2: Triangle pyramid
 * Demonstrates triangle primitives forming a 3D shape
 */
Scene create_pyramid_scene() {
    Scene scene;
    auto material = nullptr;
    
    // Pyramid apex
    glm::vec3 apex(0.0f, 1.0f, -3.0f);
    
    // Base corners
    glm::vec3 base1(-0.7f, -0.5f, -2.3f);
    glm::vec3 base2(0.7f, -0.5f, -2.3f);
    glm::vec3 base3(0.7f, -0.5f, -3.7f);
    glm::vec3 base4(-0.7f, -0.5f, -3.7f);
    
    // Four triangle faces
    scene.add(std::make_shared<Triangle>(apex, base2, base1, material)); // Front
    scene.add(std::make_shared<Triangle>(apex, base3, base2, material)); // Right
    scene.add(std::make_shared<Triangle>(apex, base4, base3, material)); // Back
    scene.add(std::make_shared<Triangle>(apex, base1, base4, material)); // Left
    
    // Ground plane
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        material
    ));
    
    return scene;
}

/**
 * @brief Scene 3: Box composition
 * Demonstrates box primitives - simple room or Minecraft-style blocks
 */
Scene create_box_scene() {
    Scene scene;
    auto material = nullptr;
    
    // Platform of boxes
    scene.add(std::make_shared<Box>(
        glm::vec3(-1.0f, -0.5f, -2.5f),
        glm::vec3(-0.3f, -0.2f, -3.2f),
        material
    ));
    
    scene.add(std::make_shared<Box>(
        glm::vec3(0.3f, -0.5f, -2.5f),
        glm::vec3(1.0f, -0.1f, -3.2f),
        material
    ));
    
    // Floating box
    scene.add(std::make_shared<Box>(
        glm::vec3(-0.3f, 0.5f, -3.0f),
        glm::vec3(0.3f, 1.0f, -3.5f),
        material
    ));
    
    // Ground plane
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        material
    ));
    
    return scene;
}

/**
 * @brief Scene 4: Mixed primitives
 * Combines all primitive types in one scene
 */
Scene create_mixed_scene() {
    Scene scene;
    auto material = nullptr;
    
    // Sphere
    scene.add(std::make_shared<Sphere>(glm::vec3(-0.8f, 0.2f, -2.5f), 0.4f, material));
    
    // Box
    scene.add(std::make_shared<Box>(
        glm::vec3(0.3f, -0.3f, -2.8f),
        glm::vec3(0.9f, 0.3f, -3.4f),
        material
    ));
    
    // Triangle (standing like a wall)
    scene.add(std::make_shared<Triangle>(
        glm::vec3(-0.3f, -0.5f, -3.5f),
        glm::vec3(0.3f, -0.5f, -3.5f),
        glm::vec3(0.0f, 0.7f, -3.5f),
        material
    ));
    
    // Back wall plane
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, 0.0f, -5.0f),
        glm::vec3(0.0f, 0.0f, 1.0f),
        material
    ));
    
    // Ground plane
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        material
    ));
    
    return scene;
}

/**
 * @brief Scene 5: Cornell box inspired
 * Simple room with objects inside
 */
Scene create_cornell_box_scene() {
    Scene scene;
    auto material = nullptr;
    
    // Floor
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -1.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        material
    ));
    
    // Ceiling
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, 1.0f, 0.0f),
        glm::vec3(0.0f, -1.0f, 0.0f),
        material
    ));
    
    // Back wall
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, 0.0f, -5.0f),
        glm::vec3(0.0f, 0.0f, 1.0f),
        material
    ));
    
    // Left wall
    scene.add(std::make_shared<Plane>(
        glm::vec3(-2.0f, 0.0f, 0.0f),
        glm::vec3(1.0f, 0.0f, 0.0f),
        material
    ));
    
    // Right wall
    scene.add(std::make_shared<Plane>(
        glm::vec3(2.0f, 0.0f, 0.0f),
        glm::vec3(-1.0f, 0.0f, 0.0f),
        material
    ));
    
    // Two boxes inside
    scene.add(std::make_shared<Box>(
        glm::vec3(-0.8f, -1.0f, -3.0f),
        glm::vec3(-0.2f, -0.2f, -3.6f),
        material
    ));
    
    scene.add(std::make_shared<Box>(
        glm::vec3(0.3f, -1.0f, -2.5f),
        glm::vec3(0.8f, 0.0f, -3.0f),
        material
    ));
    
    return scene;
}

// Select which scene to use (change this to try different compositions)
Scene create_scene() {
    // return create_basic_scene();
    // return create_pyramid_scene();
    // return create_box_scene();
    return create_mixed_scene();
    // return create_cornell_box_scene();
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
    
    // Camera setup - try different positions to view different scenes
    Camera camera(
        glm::vec3(-2.0f, 1.5f, 1.0f),    // Camera position
        glm::vec3(0.0f, 0.0f, -3.0f),    // Look at point
        glm::vec3(0.0f, 1.0f, 0.0f),     // Up vector
        60.0f,                            // Vertical FOV in degrees
        ASPECT_RATIO                      // Aspect ratio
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


