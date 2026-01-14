// IMPORTANT: SIMD.h must be included FIRST before any GLM headers
// to ensure proper SIMD configuration for Apple Silicon (NEON)
#include "SIMD.h"
#include "PacketBVH.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <limits>
#include <memory>
#include <random>
#include <thread>
#include <atomic>
#include <chrono>
#include <iomanip>
#include <sstream>

#include "Ray.h"
#include "Hittable.h"
#include "Material.h"
#include "Sphere.h"
#include "Plane.h"
#include "Triangle.h"
#include "Box.h"
#include "Scene.h"
#include "BVH.h"
#include "SceneFactory.h"
#include "Camera.h"
#include "ThreadPool.h"
#include "UI.h"

// ========== CONFIGURATION ==========

const int RENDER_WIDTH = 960;
const int RENDER_HEIGHT = 800;
const int PANEL_WIDTH = 380;
const int SCREEN_WIDTH = RENDER_WIDTH + PANEL_WIDTH;
const int SCREEN_HEIGHT = RENDER_HEIGHT;
const float ASPECT_RATIO = static_cast<float>(RENDER_WIDTH) / RENDER_HEIGHT;
const int MAX_DEPTH = 100;
const int TILE_SIZE = 32;

// ========== RENDER PARAMETERS (Editable via UI) ==========

struct RenderParams {
    // Threading
    int num_threads = 8;
    int max_threads = 16;
    
    // Sampling
    int samples_per_pixel = 100;
    int max_depth = 50;
    
    // Camera position
    float cam_pos_x = -2.0f;
    float cam_pos_y = 1.5f;
    float cam_pos_z = 1.0f;
    
    // Camera look-at
    float cam_look_x = 0.0f;
    float cam_look_y = 0.0f;
    float cam_look_z = -3.0f;
    
    // Camera parameters
    float fov = 60.0f;
    float aperture = 0.1f;
    float focus_dist = 0.0f;  // 0 = auto-calculate
    
    // Scene
    int current_scene = 1;
    
    // SIMD/Packet tracing settings
    bool use_packet_tracing = true;  // Enable packet tracing by default
    
    // Performance tracking
    double last_render_time = 0.0;
    double baseline_time = 0.0;
    int baseline_threads = 0;
    
    void auto_focus_dist() {
        if (focus_dist <= 0.0f) {
            glm::vec3 pos(cam_pos_x, cam_pos_y, cam_pos_z);
            glm::vec3 look(cam_look_x, cam_look_y, cam_look_z);
            focus_dist = glm::length(pos - look);
        }
    }
    
    Camera create_camera() const {
        glm::vec3 pos(cam_pos_x, cam_pos_y, cam_pos_z);
        glm::vec3 look(cam_look_x, cam_look_y, cam_look_z);
        float fd = focus_dist > 0.0f ? focus_dist : glm::length(pos - look);
        return Camera(pos, look, glm::vec3(0.0f, 1.0f, 0.0f), fov, ASPECT_RATIO, aperture, fd);
    }
};

// Global state
RenderParams g_params;
std::unique_ptr<ThreadPool> g_thread_pool = nullptr;
SceneFactory g_scene_factory;

// ========== RAY TRACING CORE ==========

glm::vec3 trace_ray(const Ray& ray, const Hittable& scene, int depth) {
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

// ========== RENDERING ==========

void ensure_thread_pool(int num_threads) {
    if (!g_thread_pool || static_cast<int>(g_thread_pool->thread_count()) != num_threads) {
        g_thread_pool = std::make_unique<ThreadPool>(num_threads);
    }
}

double render(SDL_Surface* surface, const Camera& camera, const Hittable& scene, int samples) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "Rendering " << RENDER_WIDTH << "x" << RENDER_HEIGHT << " image..." << std::endl;
    std::cout << "Scene: " << SceneFactory::get_scene_name(g_params.current_scene) << std::endl;
    std::cout << "Samples per pixel: " << samples << std::endl;
    std::cout << "Threads: " << g_params.num_threads << std::endl;
    std::cout << "Max ray depth: " << g_params.max_depth << std::endl;
    
    ensure_thread_pool(g_params.num_threads);
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    RenderContext context(RENDER_WIDTH, RENDER_HEIGHT, TILE_SIZE, TILE_SIZE);
    TileRenderer tile_renderer(*g_thread_pool, context);
    
    std::cout << "Tiles: " << context.tiles_x << "x" << context.tiles_y 
              << " = " << context.total_tiles << " total" << std::endl;
    
    const int max_depth = g_params.max_depth;
    
    tile_renderer.render([&camera, &scene, samples, max_depth](const Tile& tile, RenderContext& ctx) {
        thread_local std::mt19937 gen(std::random_device{}());
        thread_local std::uniform_real_distribution<float> dis(0.0f, 1.0f);
        
        for (int j = tile.y_start; j < tile.y_end; ++j) {
            for (int i = tile.x_start; i < tile.x_end; ++i) {
                glm::vec3 pixel_color(0.0f, 0.0f, 0.0f);
                
                for (int s = 0; s < samples; ++s) {
                    float u = (static_cast<float>(i) + dis(gen)) / (RENDER_WIDTH - 1);
                    float v = (static_cast<float>(RENDER_HEIGHT - 1 - j) + dis(gen)) / (RENDER_HEIGHT - 1);
                    
                    Ray ray = camera.get_ray(u, v);
                    pixel_color += trace_ray(ray, scene, max_depth);
                }
                
                pixel_color /= static_cast<float>(samples);
                
                // Gamma correction
                pixel_color = glm::vec3(
                    std::sqrt(std::max(0.0f, pixel_color.r)),
                    std::sqrt(std::max(0.0f, pixel_color.g)),
                    std::sqrt(std::max(0.0f, pixel_color.b))
                );
                
                ctx.set_pixel(i, j,
                    glm::clamp(pixel_color.r, 0.0f, 1.0f),
                    glm::clamp(pixel_color.g, 0.0f, 1.0f),
                    glm::clamp(pixel_color.b, 0.0f, 1.0f));
            }
        }
    });
    
    // Copy to SDL surface
    SDL_LockSurface(surface);
    Uint32* pixels = (Uint32*)surface->pixels;
    for (int j = 0; j < RENDER_HEIGHT; ++j) {
        for (int i = 0; i < RENDER_WIDTH; ++i) {
            float r, g, b;
            context.get_pixel(i, j, r, g, b);
            Uint32 pixel = SDL_MapRGB(surface->format,
                static_cast<Uint8>(r * 255.999f),
                static_cast<Uint8>(g * 255.999f),
                static_cast<Uint8>(b * 255.999f));
            pixels[j * surface->w + i] = pixel;
        }
    }
    SDL_UnlockSurface(surface);
    
    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;
    double elapsed_seconds = elapsed.count();
    
    std::cout << "Complete! Time: " << std::fixed << std::setprecision(2) 
              << elapsed_seconds << " seconds" << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    return elapsed_seconds;
}

// ========== UI DRAWING ==========

void draw_ui(UIContext& ctx, bool& should_render, bool& scene_changed) {
    // Clear panel background
    draw_rect(ctx.surface, RENDER_WIDTH, 0, PANEL_WIDTH, SCREEN_HEIGHT, ctx.colors.background);
    
    // Reset layout with better margins
    ctx.layout_x = RENDER_WIDTH + 15;
    ctx.layout_y = 15;
    ctx.panel_width = PANEL_WIDTH - 20;
    ctx.line_height = 24;
    
    // Title
    draw_text(ctx.surface, ctx.font, "RAY TRACER", ctx.layout_x, ctx.layout_y, ctx.colors.accent);
    ctx.advance_line(30);
    
    // ========== SCENE SECTION ==========
    ui_section(ctx, "Scene");
    
    if (ui_scene_selector(ctx, "Scene", g_params.current_scene,
                          SceneFactory::get_scene_count(),
                          SceneFactory::get_scene_name(g_params.current_scene))) {
        scene_changed = true;
    }
    
    ui_separator(ctx);
    
    // ========== RENDER SETTINGS ==========
    ui_section(ctx, "Render Settings");
    
    ui_int_input(ctx, "Threads", g_params.num_threads, 1, g_params.max_threads);
    ui_int_input(ctx, "Samples/px", g_params.samples_per_pixel, 1, 1000, 10);
    ui_int_input(ctx, "Max Depth", g_params.max_depth, 1, 200, 5);
    
    ui_separator(ctx);
    
    // ========== CAMERA POSITION ==========
    ui_section(ctx, "Camera Position");
    
    ui_slider(ctx, "X", g_params.cam_pos_x, -15.0f, 15.0f);
    ui_slider(ctx, "Y", g_params.cam_pos_y, -10.0f, 15.0f);
    ui_slider(ctx, "Z", g_params.cam_pos_z, -15.0f, 15.0f);
    
    ui_separator(ctx);
    
    // ========== CAMERA LOOK-AT ==========
    ui_section(ctx, "Look-At Target");
    
    ui_slider(ctx, "X", g_params.cam_look_x, -15.0f, 15.0f);
    ui_slider(ctx, "Y", g_params.cam_look_y, -10.0f, 10.0f);
    ui_slider(ctx, "Z", g_params.cam_look_z, -20.0f, 10.0f);
    
    ui_separator(ctx);
    
    // ========== CAMERA LENS ==========
    ui_section(ctx, "Camera Lens");
    
    ui_slider(ctx, "FOV", g_params.fov, 10.0f, 120.0f, 0);
    ui_slider(ctx, "Aperture", g_params.aperture, 0.0f, 2.0f, 2);
    ui_slider(ctx, "Focus", g_params.focus_dist, 0.1f, 25.0f, 1);
    
    ui_spacer(ctx, 10);
    
    // ========== ACTIONS ==========
    if (ui_button(ctx, "RENDER  [R]")) {
        should_render = true;
    }
    
    // Two buttons side by side
    int half_width = (ctx.panel_width - ctx.padding) / 2 - 5;
    int saved_y = ctx.layout_y;
    int saved_x = ctx.layout_x;
    
    if (ui_button(ctx, "Baseline", half_width)) {
        g_params.baseline_time = g_params.last_render_time;
        g_params.baseline_threads = g_params.num_threads;
        std::cout << "Baseline set: " << g_params.baseline_time << "s with "
                  << g_params.baseline_threads << " threads" << std::endl;
    }
    
    ctx.layout_y = saved_y;
    ctx.layout_x = saved_x + half_width + 10;
    
    if (ui_button(ctx, "Reset Cam", half_width)) {
        g_params.cam_pos_x = -2.0f;
        g_params.cam_pos_y = 1.5f;
        g_params.cam_pos_z = 1.0f;
        g_params.cam_look_x = 0.0f;
        g_params.cam_look_y = 0.0f;
        g_params.cam_look_z = -3.0f;
        g_params.fov = 60.0f;
        g_params.aperture = 0.1f;
        g_params.focus_dist = 0.0f;
    }
    
    ctx.layout_x = saved_x;
    ui_separator(ctx);
    
    // ========== PERFORMANCE ==========
    ui_section(ctx, "Performance");
    
    if (g_params.last_render_time > 0.0) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(2) << g_params.last_render_time << "s";
        ui_value(ctx, "Time", ss.str());
        
        double rays_per_sec = (RENDER_WIDTH * RENDER_HEIGHT * g_params.samples_per_pixel) / g_params.last_render_time;
        ss.str("");
        ss << std::fixed << std::setprecision(1) << (rays_per_sec / 1000000.0) << " M/s";
        ui_value(ctx, "Rays", ss.str());
        
        if (g_params.baseline_time > 0.0) {
            double speedup = g_params.baseline_time / g_params.last_render_time;
            ss.str("");
            ss << std::fixed << std::setprecision(2) << speedup << "x";
            ui_value(ctx, "Speedup", ss.str());
            
            double efficiency = (speedup / g_params.num_threads) * 100.0;
            ss.str("");
            ss << std::fixed << std::setprecision(1) << efficiency << "%";
            ui_value(ctx, "Efficiency", ss.str());
        }
    } else {
        ui_label(ctx, "Press R to render", ctx.colors.text_dim);
    }
    
    // Keyboard hints at bottom
    ctx.layout_y = SCREEN_HEIGHT - 25;
    draw_text(ctx.surface, ctx.font_small, "R = Render | ESC = Quit",
              ctx.layout_x, ctx.layout_y, ctx.colors.text_dim);
}

// ========== MAIN FUNCTION ==========

int main(int argc, char* argv[]) {
    // Suppress unused parameter warnings
    (void)argc;
    (void)argv;
    
    // Initialize thread count
    g_params.max_threads = get_performance_core_count();
    g_params.num_threads = g_params.max_threads;
    
    std::cout << "========================================" << std::endl;
    std::cout << "CPU Ray Tracer with BVH Acceleration" << std::endl;
    std::cout << "Total hardware threads: " << std::thread::hardware_concurrency() << std::endl;
    std::cout << "Performance cores: " << g_params.max_threads << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    // Print SIMD diagnostics
    simd::print_simd_diagnostics();
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL init failed: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    if (TTF_Init() < 0) {
        std::cerr << "TTF init failed: " << TTF_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }
    
    SDL_Window* window = SDL_CreateWindow(
        "CPU Ray Tracer - BVH Accelerated",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH, SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        TTF_Quit();
        SDL_Quit();
        return 1;
    }
    
    // Load fonts
    TTF_Font* font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 16);
    TTF_Font* font_small = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", 13);
    if (!font || !font_small) {
        // Try alternative paths
        font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16);
        font_small = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 13);
    }
    
    SDL_Surface* surface = SDL_GetWindowSurface(window);
    
    // Setup UI context
    UIContext ui_ctx;
    ui_ctx.surface = surface;
    ui_ctx.font = font;
    ui_ctx.font_small = font_small;
    ui_ctx.panel_width = PANEL_WIDTH;
    
    // Create initial scene
    std::cout << "Building initial scene..." << std::endl;
    auto scene = g_scene_factory.create_bvh_scene(g_params.current_scene);
    
    // Initial render
    g_params.auto_focus_dist();
    Camera camera = g_params.create_camera();
    g_params.last_render_time = render(surface, camera, *scene, g_params.samples_per_pixel);
    
    bool running = true;
    SDL_Event event;
    bool mouse_was_down = false;
    
    while (running) {
        // Reset frame state
        ui_ctx.reset_frame();
        ui_ctx.mouse_clicked = false;
        ui_ctx.mouse_released = false;
        
        // Process events
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    running = false;
                    break;
                    
                case SDL_MOUSEMOTION:
                    ui_ctx.mouse_x = event.motion.x;
                    ui_ctx.mouse_y = event.motion.y;
                    break;
                    
                case SDL_MOUSEBUTTONDOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        ui_ctx.mouse_down = true;
                        ui_ctx.mouse_clicked = true;
                        mouse_was_down = true;
                    }
                    break;
                    
                case SDL_MOUSEBUTTONUP:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        ui_ctx.mouse_down = false;
                        ui_ctx.mouse_released = true;
                        mouse_was_down = false;
                    }
                    break;
                    
                case SDL_KEYDOWN:
                    // First, let the scene selector handle the key if it's editing
                    if (ui_scene_selector_is_editing()) {
                        if (ui_scene_selector_handle_key(g_params.current_scene,
                                                         SceneFactory::get_scene_count(),
                                                         event.key.keysym.sym, 0)) {
                            // Scene changed via direct input
                            std::cout << "\nSwitching to scene " << g_params.current_scene
                                      << " (" << SceneFactory::get_scene_name(g_params.current_scene) << ")..." << std::endl;
                            scene = g_scene_factory.create_bvh_scene(g_params.current_scene);
                            camera = g_params.create_camera();
                            g_params.last_render_time = render(surface, camera, *scene, g_params.samples_per_pixel);
                        }
                    } else {
                        // Normal key handling when not editing scene selector
                        if (event.key.keysym.sym == SDLK_ESCAPE) {
                            running = false;
                        } else if (event.key.keysym.sym == SDLK_r) {
                            // Re-render with current settings
                            camera = g_params.create_camera();
                            g_params.last_render_time = render(surface, camera, *scene,
                                                               g_params.samples_per_pixel);
                        }
                    }
                    break;
                    
                case SDL_TEXTINPUT:
                    // Handle typed characters for scene selector
                    if (ui_scene_selector_is_editing() && event.text.text[0]) {
                        if (ui_scene_selector_handle_key(g_params.current_scene,
                                                         SceneFactory::get_scene_count(),
                                                         0, event.text.text[0])) {
                            // Scene changed via direct input
                            std::cout << "\nSwitching to scene " << g_params.current_scene
                                      << " (" << SceneFactory::get_scene_name(g_params.current_scene) << ")..." << std::endl;
                            scene = g_scene_factory.create_bvh_scene(g_params.current_scene);
                            camera = g_params.create_camera();
                            g_params.last_render_time = render(surface, camera, *scene, g_params.samples_per_pixel);
                        }
                    }
                    break;
            }
        }
        
        // Draw UI
        bool should_render = false;
        bool scene_changed = false;
        draw_ui(ui_ctx, should_render, scene_changed);
        
        // Handle scene change
        if (scene_changed) {
            std::cout << "\nSwitching to scene " << g_params.current_scene 
                      << " (" << SceneFactory::get_scene_name(g_params.current_scene) << ")..." << std::endl;
            scene = g_scene_factory.create_bvh_scene(g_params.current_scene);
            should_render = true;
        }
        
        // Render if requested
        if (should_render) {
            camera = g_params.create_camera();
            g_params.last_render_time = render(surface, camera, *scene, g_params.samples_per_pixel);
        }
        
        SDL_UpdateWindowSurface(window);
        SDL_Delay(16);  // ~60 FPS for UI
    }
    
    // Cleanup
    if (font) TTF_CloseFont(font);
    if (font_small) TTF_CloseFont(font_small);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    
    return 0;
}
