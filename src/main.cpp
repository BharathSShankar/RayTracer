#include <SDL2/SDL.h>
#include <glm/glm.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <memory>
#include <random>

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
const int MAX_DEPTH = 100;
const int SAMPLES_PER_PIXEL = 250;

// TODO PHASE 5: Multithreading - Add thread pool for parallel rendering
// TODO PHASE 5: Progressive rendering - Display partial results during render

// ========== COLOR UTILITY FUNCTIONS ==========

glm::ivec3 color_to_rgb(const glm::vec3& color) {
    glm::vec3 gamma_corrected(
        std::sqrt(color.r),
        std::sqrt(color.g),
        std::sqrt(color.b)
    );
    
    return glm::ivec3(
        static_cast<int>(255.999f * glm::clamp(gamma_corrected.r, 0.0f, 1.0f)),
        static_cast<int>(255.999f * glm::clamp(gamma_corrected.g, 0.0f, 1.0f)),
        static_cast<int>(255.999f * glm::clamp(gamma_corrected.b, 0.0f, 1.0f))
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

glm::vec3 trace_ray(const Ray& ray, const Scene& scene, int depth) {
    if (depth <= 0) {
        return glm::vec3(0.0f, 0.0f, 0.0f);
    }

    HitRecord record;

    if (scene.hit(ray, 0.001f, std::numeric_limits<float>::infinity(), record)) {
        Ray scattered;
        glm::vec3 attenuation;

        if (record.material->scatter(ray, record, attenuation, scattered)) {
            return attenuation * trace_ray(scattered, scene, depth - 1);
        }

        return glm::vec3(0.0f, 0.0f, 0.0f);
    }
    
    // Sky gradient background
    glm::vec3 unit_direction = glm::normalize(ray.direction);
    float t = 0.5f * (unit_direction.y + 1.0f);
    return (1.0f - t) * glm::vec3(1.0f, 1.0f, 1.0f) + t * glm::vec3(0.5f, 0.7f, 1.0f);
}

// ========== SCENE COMPOSITION EXAMPLES ==========

Scene create_basic_scene() {
    Scene scene;
    
    auto red = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.2f, 0.2f));
    auto green = std::make_shared<Lambertian>(glm::vec3(0.2f, 0.8f, 0.2f));
    auto blue = std::make_shared<Lambertian>(glm::vec3(0.2f, 0.2f, 0.8f));
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.5f, 0.5f, 0.5f));
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, red));
    scene.add(std::make_shared<Sphere>(glm::vec3(-1.2f, 0.3f, -2.5f), 0.4f, green));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.0f, -0.2f, -2.0f), 0.3f, blue));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        ground
    ));
    
    return scene;
}

Scene create_pyramid_scene() {
    Scene scene;
    
    auto pyramid_material = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.4f, 0.2f));
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.6f, 0.6f, 0.6f));
    
    glm::vec3 apex(0.0f, 1.0f, -3.0f);
    glm::vec3 base1(-0.7f, -0.5f, -2.3f);
    glm::vec3 base2(0.7f, -0.5f, -2.3f);
    glm::vec3 base3(0.7f, -0.5f, -3.7f);
    glm::vec3 base4(-0.7f, -0.5f, -3.7f);
    
    scene.add(std::make_shared<Triangle>(apex, base2, base1, pyramid_material));
    scene.add(std::make_shared<Triangle>(apex, base3, base2, pyramid_material));
    scene.add(std::make_shared<Triangle>(apex, base4, base3, pyramid_material));
    scene.add(std::make_shared<Triangle>(apex, base1, base4, pyramid_material));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        ground
    ));
    
    return scene;
}

Scene create_box_scene() {
    Scene scene;
    
    auto box1_mat = std::make_shared<Lambertian>(glm::vec3(0.7f, 0.3f, 0.3f));
    auto box2_mat = std::make_shared<Lambertian>(glm::vec3(0.3f, 0.7f, 0.3f));
    auto box3_mat = std::make_shared<Metal>(glm::vec3(0.7f, 0.7f, 0.9f), 0.2f);
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.5f, 0.5f, 0.5f));
    
    scene.add(std::make_shared<Box>(
        glm::vec3(-1.0f, -0.5f, -2.5f),
        glm::vec3(-0.3f, -0.2f, -3.2f),
        box1_mat
    ));
    
    scene.add(std::make_shared<Box>(
        glm::vec3(0.3f, -0.5f, -2.5f),
        glm::vec3(1.0f, -0.1f, -3.2f),
        box2_mat
    ));
    
    scene.add(std::make_shared<Box>(
        glm::vec3(-0.3f, 0.5f, -3.0f),
        glm::vec3(0.3f, 1.0f, -3.5f),
        box3_mat
    ));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        ground
    ));
    
    return scene;
}

Scene create_mixed_scene() {
    Scene scene;
    
    auto red_diffuse = std::make_shared<Lambertian>(glm::vec3(0.7f, 0.3f, 0.3f));
    auto green_diffuse = std::make_shared<Lambertian>(glm::vec3(0.3f, 0.7f, 0.3f));
    auto blue_diffuse = std::make_shared<Lambertian>(glm::vec3(0.3f, 0.3f, 0.7f));
    auto gray_diffuse = std::make_shared<Lambertian>(glm::vec3(0.5f, 0.5f, 0.5f));
    auto white_diffuse = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.8f, 0.8f));
    
    scene.add(std::make_shared<Sphere>(glm::vec3(-0.8f, 0.2f, -2.5f), 0.4f, red_diffuse));
    
    scene.add(std::make_shared<Box>(
        glm::vec3(0.3f, -0.3f, -2.8f),
        glm::vec3(0.9f, 0.3f, -3.4f),
        green_diffuse
    ));
    
    scene.add(std::make_shared<Triangle>(
        glm::vec3(-0.3f, -0.5f, -3.5f),
        glm::vec3(0.3f, -0.5f, -3.5f),
        glm::vec3(0.0f, 0.7f, -3.5f),
        blue_diffuse
    ));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, 0.0f, -5.0f),
        glm::vec3(0.0f, 0.0f, 1.0f),
        gray_diffuse
    ));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        white_diffuse
    ));
    
    return scene;
}

Scene create_metal_scene() {
    Scene scene;
    
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.8f, 0.8f));
    auto mirror = std::make_shared<Metal>(glm::vec3(0.9f, 0.9f, 0.9f), 0.0f);
    auto brushed_gold = std::make_shared<Metal>(glm::vec3(0.8f, 0.6f, 0.2f), 0.3f);
    auto copper = std::make_shared<Metal>(glm::vec3(0.8f, 0.5f, 0.3f), 0.1f);
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, mirror));
    scene.add(std::make_shared<Sphere>(glm::vec3(-1.2f, 0.0f, -2.5f), 0.5f, brushed_gold));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.2f, 0.0f, -2.5f), 0.5f, copper));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        ground
    ));
    
    return scene;
}

Scene create_classic_scene() {
    Scene scene;
    
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.8f, 0.0f));
    auto center = std::make_shared<Lambertian>(glm::vec3(0.1f, 0.2f, 0.5f));
    auto left = std::make_shared<Metal>(glm::vec3(0.8f, 0.8f, 0.8f), 0.3f);
    auto right = std::make_shared<Metal>(glm::vec3(0.8f, 0.6f, 0.2f), 0.0f);
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -1.0f), 0.5f, center));
    scene.add(std::make_shared<Sphere>(glm::vec3(-1.0f, 0.0f, -1.0f), 0.5f, left));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.0f, 0.0f, -1.0f), 0.5f, right));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        ground
    ));
    
    return scene;
}

Scene create_glass_scene() {
    Scene scene;
    
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.8f, 0.8f));
    auto glass = std::make_shared<Dielectric>(1.5f);
    auto water = std::make_shared<Dielectric>(1.33f);
    auto diamond = std::make_shared<Dielectric>(2.4f);
    auto red_diffuse = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.2f, 0.2f));
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, glass));
    scene.add(std::make_shared<Sphere>(glm::vec3(-1.2f, 0.0f, -2.5f), 0.5f, water));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.2f, 0.0f, -2.5f), 0.5f, diamond));
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -5.0f), 0.8f, red_diffuse));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        ground
    ));
    
    return scene;
}

Scene create_all_materials_scene() {
    Scene scene;
    
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.5f, 0.5f, 0.5f));
    auto diffuse = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.3f, 0.3f));
    auto metal = std::make_shared<Metal>(glm::vec3(0.8f, 0.8f, 0.8f), 0.0f);
    auto glass = std::make_shared<Dielectric>(1.5f);
    
    scene.add(std::make_shared<Sphere>(glm::vec3(-1.0f, 0.0f, -2.5f), 0.5f, diffuse));
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -2.5f), 0.5f, glass));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.0f, 0.0f, -2.5f), 0.5f, metal));
    
    scene.add(std::make_shared<Plane>(
        glm::vec3(0.0f, -0.5f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        ground
    ));
    
    return scene;
}

Scene create_scene(int scene_num) {
    switch(scene_num) {
        case 1: return create_basic_scene();
        case 2: return create_metal_scene();
        case 3: return create_classic_scene();
        case 4: return create_pyramid_scene();
        case 5: return create_box_scene();
        case 6: return create_mixed_scene();
        case 7: return create_glass_scene();
        case 8: return create_all_materials_scene();
        default: return create_basic_scene();
    }
}

// ========== RENDERING ==========

// TODO PHASE 5: Parallelize this function using std::thread or OpenMP
// TODO PHASE 5: Implement BVH acceleration structure for scene.hit()
void render(SDL_Surface* surface, const Camera& camera, const Scene& scene) {
    std::cout << "Rendering " << SCREEN_WIDTH << "x" << SCREEN_HEIGHT << " image..." << std::endl;
    std::cout << "Using " << SAMPLES_PER_PIXEL << " samples per pixel for anti-aliasing" << std::endl;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(0.0f, 1.0f);
    
    SDL_LockSurface(surface);
    
    for (int j = 0; j < SCREEN_HEIGHT; ++j) {
        if (j % 50 == 0) {
            std::cout << "Scanline " << j << " / " << SCREEN_HEIGHT << std::endl;
        }
        
        for (int i = 0; i < SCREEN_WIDTH; ++i) {
            glm::vec3 pixel_color(0.0f, 0.0f, 0.0f);
            
            for (int s = 0; s < SAMPLES_PER_PIXEL; ++s) {
                float random_u = dis(gen);
                float random_v = dis(gen);
                
                float u = (static_cast<float>(i) + random_u) / (SCREEN_WIDTH - 1);
                float v = (static_cast<float>(SCREEN_HEIGHT - 1 - j) + random_v) / (SCREEN_HEIGHT - 1);
                
                Ray ray = camera.get_ray(u, v);
                pixel_color += trace_ray(ray, scene, MAX_DEPTH);
            }
            
            pixel_color /= static_cast<float>(SAMPLES_PER_PIXEL);
            set_pixel(surface, i, j, pixel_color);
        }
    }
    
    SDL_UnlockSurface(surface);
    std::cout << "Rendering complete!" << std::endl;
}

// ========== MAIN FUNCTION ==========

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    SDL_Window* window = SDL_CreateWindow(
        "CPU Ray Tracer - Scene Switcher",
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
    
    Camera camera(
        glm::vec3(-2.0f, 1.5f, 1.0f),
        glm::vec3(0.0f, 0.0f, -3.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        60.0f,
        ASPECT_RATIO,
        0.1f,
        glm::length(glm::vec3(-2.0f, 1.5f, 1.0f) - glm::vec3(0.0f, 0.0f, -3.0f))
    );

    int current_scene = 1;
    Scene scene = create_scene(current_scene);
    
    std::cout << "\n=== Scene " << current_scene << " ===" << std::endl;
    render(surface, camera, scene);
    SDL_UpdateWindowSurface(window);
    
    bool running = true;
    SDL_Event event;
    
    std::cout << "\n======================================" << std::endl;
    std::cout << "CONTROLS:" << std::endl;
    std::cout << "  1-8: Switch scenes" << std::endl;
    std::cout << "    1: Basic spheres (diffuse)" << std::endl;
    std::cout << "    2: Metal showcase (reflective)" << std::endl;
    std::cout << "    3: Classic three-sphere (metal+diffuse)" << std::endl;
    std::cout << "    4: Pyramid (triangles)" << std::endl;
    std::cout << "    5: Boxes (metal+diffuse)" << std::endl;
    std::cout << "    6: Mixed primitives" << std::endl;
    std::cout << "    7: Glass showcase (dielectric)" << std::endl;
    std::cout << "    8: All materials (diffuse+metal+glass)" << std::endl;
    std::cout << "  ESC: Exit" << std::endl;
    std::cout << "======================================\n" << std::endl;
    
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                int new_scene = current_scene;
                
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_1: new_scene = 1; break;
                    case SDLK_2: new_scene = 2; break;
                    case SDLK_3: new_scene = 3; break;
                    case SDLK_4: new_scene = 4; break;
                    case SDLK_5: new_scene = 5; break;
                    case SDLK_6: new_scene = 6; break;
                    case SDLK_7: new_scene = 7; break;
                    case SDLK_8: new_scene = 8; break;
                }
                
                if (new_scene != current_scene) {
                    current_scene = new_scene;
                    std::cout << "\n=== Switching to Scene " << current_scene << " ===" << std::endl;
                    scene = create_scene(current_scene);
                    render(surface, camera, scene);
                    SDL_UpdateWindowSurface(window);
                }
            }
        }
        
        SDL_Delay(16);
    }
    
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    return 0;
}
