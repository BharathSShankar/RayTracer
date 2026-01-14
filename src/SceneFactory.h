#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <memory>
#include <random>
#include <string>
#include <functional>

#include "Scene.h"
#include "BVH.h"
#include "Sphere.h"
#include "Plane.h"
#include "Triangle.h"
#include "Box.h"
#include "Material.h"

/**
 * @brief Scene factory for creating predefined scenes
 * 
 * Separates scene creation logic from the main rendering code.
 * Provides a variety of test scenes including large scenes for
 * BVH performance testing.
 */
class SceneFactory {
private:
    // Random number generator for procedural scene generation
    std::mt19937 rng;
    
    float random_float() {
        std::uniform_real_distribution<float> dis(0.0f, 1.0f);
        return dis(rng);
    }
    
    float random_float(float min, float max) {
        return min + (max - min) * random_float();
    }
    
    glm::vec3 random_color() {
        return glm::vec3(random_float(), random_float(), random_float());
    }
    
    glm::vec3 random_color_vibrant() {
        // Generate more vibrant colors by ensuring at least one channel is high
        glm::vec3 color = random_color();
        int bright_channel = static_cast<int>(random_float() * 3);
        color[bright_channel] = random_float(0.7f, 1.0f);
        return color;
    }

public:
    SceneFactory(unsigned int seed = 42) : rng(seed) {}
    
    /**
     * @brief Get the number of available scenes
     */
    static int get_scene_count() { return 12; }
    
    /**
     * @brief Get the name of a scene by index
     */
    static std::string get_scene_name(int index) {
        switch (index) {
            case 1: return "Basic Spheres";
            case 2: return "Metal Spheres";
            case 3: return "Classic 3-Sphere";
            case 4: return "Pyramid";
            case 5: return "Boxes";
            case 6: return "Mixed Primitives";
            case 7: return "Glass Spheres";
            case 8: return "All Materials";
            case 9: return "Random Spheres (100+)";
            case 10: return "Sphere Grid (121)";
            case 11: return "Cornell Box Style";
            case 12: return "Mixed Large Scene (150+)";
            default: return "Unknown";
        }
    }

    // ========== ORIGINAL SCENES ==========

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

    // ========== NEW LARGE SCENES ==========

    /**
     * @brief Creates a scene with 100+ randomly placed spheres
     * Great for testing BVH performance
     */
    Scene create_random_spheres_scene() {
        Scene scene;
        rng.seed(42);  // Reset for reproducibility
        
        // Ground plane
        auto ground = std::make_shared<Lambertian>(glm::vec3(0.5f, 0.5f, 0.5f));
        scene.add(std::make_shared<Plane>(
            glm::vec3(0.0f, -0.5f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f),
            ground
        ));
        
        // Large central spheres (3 showcase spheres)
        auto glass = std::make_shared<Dielectric>(1.5f);
        auto diffuse = std::make_shared<Lambertian>(glm::vec3(0.4f, 0.2f, 0.1f));
        auto metal = std::make_shared<Metal>(glm::vec3(0.7f, 0.6f, 0.5f), 0.0f);
        
        scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.5f, -3.0f), 0.5f, glass));
        scene.add(std::make_shared<Sphere>(glm::vec3(-2.0f, 0.5f, -4.0f), 0.5f, diffuse));
        scene.add(std::make_shared<Sphere>(glm::vec3(2.0f, 0.5f, -4.0f), 0.5f, metal));
        
        // Generate 100+ random small spheres
        int sphere_count = 0;
        for (int a = -5; a < 5; a++) {
            for (int b = -8; b < 0; b++) {
                float choose_mat = random_float();
                glm::vec3 center(
                    a + 0.9f * random_float(),
                    -0.3f,
                    b + 0.9f * random_float()
                );
                
                // Avoid placing spheres too close to showcase spheres
                if (glm::length(center - glm::vec3(0.0f, 0.5f, -3.0f)) > 1.0f &&
                    glm::length(center - glm::vec3(-2.0f, 0.5f, -4.0f)) > 1.0f &&
                    glm::length(center - glm::vec3(2.0f, 0.5f, -4.0f)) > 1.0f) {
                    
                    std::shared_ptr<Material> sphere_material;
                    
                    if (choose_mat < 0.6f) {
                        // Diffuse
                        auto albedo = random_color() * random_color();
                        sphere_material = std::make_shared<Lambertian>(albedo);
                    } else if (choose_mat < 0.85f) {
                        // Metal
                        auto albedo = random_color() * 0.5f + glm::vec3(0.5f);
                        auto fuzz = random_float() * 0.5f;
                        sphere_material = std::make_shared<Metal>(albedo, fuzz);
                    } else {
                        // Glass
                        sphere_material = std::make_shared<Dielectric>(1.5f);
                    }
                    
                    scene.add(std::make_shared<Sphere>(center, 0.15f, sphere_material));
                    sphere_count++;
                }
            }
        }
        
        std::cout << "Random spheres scene: " << sphere_count + 3 << " spheres" << std::endl;
        return scene;
    }

    /**
     * @brief Creates an 11x11 grid of spheres (121 total)
     * Uniform distribution for consistent BVH testing
     */
    Scene create_sphere_grid_scene() {
        Scene scene;
        rng.seed(42);
        
        // Ground plane
        auto ground = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.8f, 0.8f));
        scene.add(std::make_shared<Plane>(
            glm::vec3(0.0f, -0.5f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f),
            ground
        ));
        
        // Create 11x11 grid of spheres
        int grid_size = 11;
        float spacing = 0.5f;
        float start_x = -((grid_size - 1) * spacing) / 2.0f;
        float start_z = -7.0f;
        
        for (int i = 0; i < grid_size; i++) {
            for (int j = 0; j < grid_size; j++) {
                float x = start_x + i * spacing;
                float z = start_z + j * spacing;
                float y = -0.35f;
                
                // Create color gradient based on position
                float u = static_cast<float>(i) / (grid_size - 1);
                float v = static_cast<float>(j) / (grid_size - 1);
                
                glm::vec3 color(u, 0.3f + 0.4f * v, 1.0f - u);
                
                std::shared_ptr<Material> mat;
                float mat_choice = random_float();
                
                if (mat_choice < 0.5f) {
                    mat = std::make_shared<Lambertian>(color);
                } else if (mat_choice < 0.8f) {
                    mat = std::make_shared<Metal>(color * 0.5f + glm::vec3(0.5f), random_float() * 0.3f);
                } else {
                    mat = std::make_shared<Dielectric>(1.5f);
                }
                
                scene.add(std::make_shared<Sphere>(glm::vec3(x, y, z), 0.15f, mat));
            }
        }
        
        std::cout << "Sphere grid scene: " << grid_size * grid_size << " spheres" << std::endl;
        return scene;
    }

    /**
     * @brief Cornell box-style scene with multiple objects
     */
    Scene create_cornell_style_scene() {
        Scene scene;
        
        // Materials
        auto white = std::make_shared<Lambertian>(glm::vec3(0.73f, 0.73f, 0.73f));
        auto red = std::make_shared<Lambertian>(glm::vec3(0.65f, 0.05f, 0.05f));
        auto green = std::make_shared<Lambertian>(glm::vec3(0.12f, 0.45f, 0.15f));
        auto glass = std::make_shared<Dielectric>(1.5f);
        auto metal = std::make_shared<Metal>(glm::vec3(0.8f, 0.8f, 0.9f), 0.0f);
        
        // Floor (white)
        scene.add(std::make_shared<Plane>(
            glm::vec3(0.0f, -1.0f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f),
            white
        ));
        
        // Back wall (white)
        scene.add(std::make_shared<Plane>(
            glm::vec3(0.0f, 0.0f, -5.0f),
            glm::vec3(0.0f, 0.0f, 1.0f),
            white
        ));
        
        // Left wall (red)
        scene.add(std::make_shared<Plane>(
            glm::vec3(-2.0f, 0.0f, 0.0f),
            glm::vec3(1.0f, 0.0f, 0.0f),
            red
        ));
        
        // Right wall (green)
        scene.add(std::make_shared<Plane>(
            glm::vec3(2.0f, 0.0f, 0.0f),
            glm::vec3(-1.0f, 0.0f, 0.0f),
            green
        ));
        
        // Two boxes
        scene.add(std::make_shared<Box>(
            glm::vec3(-1.2f, -1.0f, -3.5f),
            glm::vec3(-0.4f, 0.2f, -2.7f),
            white
        ));
        
        scene.add(std::make_shared<Box>(
            glm::vec3(0.4f, -1.0f, -4.0f),
            glm::vec3(1.2f, -0.2f, -3.2f),
            white
        ));
        
        // Glass sphere
        scene.add(std::make_shared<Sphere>(glm::vec3(-0.8f, -0.5f, -2.5f), 0.3f, glass));
        
        // Metal sphere
        scene.add(std::make_shared<Sphere>(glm::vec3(0.8f, -0.7f, -3.0f), 0.3f, metal));
        
        return scene;
    }

    /**
     * @brief Large mixed scene with 150+ objects of various types
     * Tests BVH with diverse primitive types
     */
    Scene create_mixed_large_scene() {
        Scene scene;
        rng.seed(42);
        
        // Ground plane
        auto ground = std::make_shared<Lambertian>(glm::vec3(0.4f, 0.4f, 0.4f));
        scene.add(std::make_shared<Plane>(
            glm::vec3(0.0f, -0.5f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f),
            ground
        ));
        
        int object_count = 0;
        
        // 80 random spheres
        for (int i = 0; i < 80; i++) {
            float x = random_float(-4.0f, 4.0f);
            float z = random_float(-8.0f, -1.0f);
            float radius = random_float(0.08f, 0.2f);
            float y = -0.5f + radius;
            
            std::shared_ptr<Material> mat;
            float choice = random_float();
            if (choice < 0.5f) {
                mat = std::make_shared<Lambertian>(random_color_vibrant());
            } else if (choice < 0.8f) {
                mat = std::make_shared<Metal>(random_color() * 0.5f + glm::vec3(0.5f), random_float() * 0.3f);
            } else {
                mat = std::make_shared<Dielectric>(1.5f);
            }
            
            scene.add(std::make_shared<Sphere>(glm::vec3(x, y, z), radius, mat));
            object_count++;
        }
        
        // 40 random boxes
        for (int i = 0; i < 40; i++) {
            float x = random_float(-4.0f, 4.0f);
            float z = random_float(-8.0f, -1.0f);
            float size_x = random_float(0.1f, 0.3f);
            float size_y = random_float(0.1f, 0.4f);
            float size_z = random_float(0.1f, 0.3f);
            
            glm::vec3 min_pt(x, -0.5f, z);
            glm::vec3 max_pt(x + size_x, -0.5f + size_y, z + size_z);
            
            std::shared_ptr<Material> mat;
            float choice = random_float();
            if (choice < 0.6f) {
                mat = std::make_shared<Lambertian>(random_color_vibrant());
            } else {
                mat = std::make_shared<Metal>(random_color() * 0.5f + glm::vec3(0.5f), random_float() * 0.4f);
            }
            
            scene.add(std::make_shared<Box>(min_pt, max_pt, mat));
            object_count++;
        }
        
        // 30 random triangles (forming small tetrahedra)
        for (int i = 0; i < 30; i++) {
            float x = random_float(-4.0f, 4.0f);
            float z = random_float(-8.0f, -1.0f);
            float size = random_float(0.1f, 0.3f);
            
            glm::vec3 v0(x, -0.5f, z);
            glm::vec3 v1(x + size, -0.5f, z);
            glm::vec3 v2(x + size/2, -0.5f + size * 1.5f, z + size/2);
            
            auto mat = std::make_shared<Lambertian>(random_color_vibrant());
            scene.add(std::make_shared<Triangle>(v0, v1, v2, mat));
            object_count++;
        }
        
        // Add a few showcase objects
        auto glass = std::make_shared<Dielectric>(1.5f);
        auto mirror = std::make_shared<Metal>(glm::vec3(0.95f, 0.95f, 0.95f), 0.0f);
        auto gold = std::make_shared<Metal>(glm::vec3(0.8f, 0.6f, 0.2f), 0.1f);
        
        scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.3f, -4.0f), 0.5f, glass));
        scene.add(std::make_shared<Sphere>(glm::vec3(-1.5f, 0.2f, -3.0f), 0.4f, mirror));
        scene.add(std::make_shared<Sphere>(glm::vec3(1.5f, 0.2f, -3.0f), 0.4f, gold));
        object_count += 3;
        
        std::cout << "Mixed large scene: " << object_count << " objects" << std::endl;
        return scene;
    }

    /**
     * @brief Main factory method to create a scene by index
     * @param scene_num Scene index (1-based)
     * @return The created scene
     */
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
            case 9: return create_random_spheres_scene();
            case 10: return create_sphere_grid_scene();
            case 11: return create_cornell_style_scene();
            case 12: return create_mixed_large_scene();
            default: return create_basic_scene();
        }
    }
    
    /**
     * @brief Create a scene and wrap it in a BVH for acceleration
     * @param scene_num Scene index (1-based)
     * @return BVHScene containing the accelerated scene
     */
    std::shared_ptr<BVHScene> create_bvh_scene(int scene_num) {
        Scene scene = create_scene(scene_num);
        return std::make_shared<BVHScene>(scene.get_objects());
    }
};
