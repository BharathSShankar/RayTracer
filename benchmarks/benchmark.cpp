// IMPORTANT: SIMD.h must be included FIRST before any GLM headers
#include "../src/SIMD.h"
#include "../src/PacketBVH.h"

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

#include "../src/Ray.h"
#include "../src/Hittable.h"
#include "../src/Material.h"
#include "../src/Sphere.h"
#include "../src/Plane.h"
#include "../src/Triangle.h"
#include "../src/Box.h"
#include "../src/Scene.h"
#include "../src/BVH.h"
#include "../src/SceneFactory.h"
#include "../src/Camera.h"
#include "../src/ThreadPool.h"

// ─── Configuration ────────────────────────────────────────────────────────────

static const int RENDER_WIDTH  = 960;
static const int RENDER_HEIGHT = 800;
static const float ASPECT_RATIO = static_cast<float>(RENDER_WIDTH) / RENDER_HEIGHT;

struct BenchConfig {
    int width         = RENDER_WIDTH;
    int height        = RENDER_HEIGHT;
    int samples       = 100;
    int max_depth     = 50;
    int tile_size     = 32;
    int threads       = get_performance_core_count();
    int scene_id      = 1;
    std::string scene_name;
};

// ─── Pixel Buffer (no SDL2 needed) ────────────────────────────────────────────

struct PixelBuffer {
    std::vector<float> data;
    int width, height;

    PixelBuffer(int w, int h) : width(w), height(h), data(w * h * 3, 0.0f) {}

    void set(int x, int y, float r, float g, float b) {
        int idx = (y * width + x) * 3;
        data[idx]     = r;
        data[idx + 1] = g;
        data[idx + 2] = b;
    }
};

// ─── Core Ray Tracing ─────────────────────────────────────────────────────────

glm::vec3 trace_ray(const Ray& ray, const Hittable& scene, int depth) {
    if (depth <= 0) return glm::vec3(0.0f);

    HitRecord record;
    if (scene.hit(ray, 0.001f, std::numeric_limits<float>::infinity(), record)) {
        Ray scattered;
        glm::vec3 attenuation;
        if (record.material->scatter(ray, record, attenuation, scattered)) {
            return attenuation * trace_ray(scattered, scene, depth - 1);
        }
        return glm::vec3(0.0f);
    }

    glm::vec3 unit_dir = glm::normalize(ray.direction);
    float t = 0.5f * (unit_dir.y + 1.0f);
    return (1.0f - t) * glm::vec3(1.0f) + t * glm::vec3(0.5f, 0.7f, 1.0f);
}

// ─── Render ───────────────────────────────────────────────────────────────────

double render_scene(const BenchConfig& cfg,
                    const Hittable& scene,
                    const Camera& camera)
{
    PixelBuffer buffer(cfg.width, cfg.height);

    ThreadPool pool(cfg.threads);
    RenderContext ctx(cfg.width, cfg.height, cfg.tile_size, cfg.tile_size);
    TileRenderer tile_renderer(pool, ctx);

    const int max_depth = cfg.max_depth;
    const int samples   = cfg.samples;

    auto start = std::chrono::high_resolution_clock::now();

    tile_renderer.render([&camera, &scene, &buffer, samples, max_depth,
                           w = cfg.width, h = cfg.height]
                          (const Tile& tile, RenderContext& rctx)
    {
        thread_local std::mt19937 gen(std::random_device{}());
        thread_local std::uniform_real_distribution<float> dis(0.0f, 1.0f);

        for (int j = tile.y_start; j < tile.y_end; ++j) {
            for (int i = tile.x_start; i < tile.x_end; ++i) {
                glm::vec3 colour(0.0f);
                for (int s = 0; s < samples; ++s) {
                    float u = (i + dis(gen)) / (w - 1);
                    float v = (h - 1 - j + dis(gen)) / (h - 1);
                    colour += trace_ray(camera.get_ray(u, v), scene, max_depth);
                }
                colour /= static_cast<float>(samples);
                colour = glm::vec3(std::sqrt(std::max(0.0f, colour.r)),
                                   std::sqrt(std::max(0.0f, colour.g)),
                                   std::sqrt(std::max(0.0f, colour.b)));
                rctx.set_pixel(i, j,
                    glm::clamp(colour.r, 0.0f, 1.0f),
                    glm::clamp(colour.g, 0.0f, 1.0f),
                    glm::clamp(colour.b, 0.0f, 1.0f));
            }
        }
    });

    auto end = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double>(end - start).count();
}

// ─── Results Table ────────────────────────────────────────────────────────────

struct Result {
    std::string scene;
    int threads;
    int samples;
    double seconds;
    double mrays_per_sec;
    double speedup;   // vs 1-thread baseline
};

void print_row(const Result& r) {
    std::cout << std::left  << std::setw(28) << r.scene
              << std::right << std::setw(8)  << r.threads
              << std::setw(10) << r.samples
              << std::fixed << std::setprecision(2)
              << std::setw(10) << r.seconds  << "s"
              << std::setw(10) << r.mrays_per_sec << " M/s"
              << std::setw(8)  << std::setprecision(1) << r.speedup  << "x"
              << "\n";
}

// ─── Main ─────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "========================================\n";
    std::cout << "  CPU Ray Tracer — Headless Benchmark\n";
    std::cout << "========================================\n";

    int total_hw   = static_cast<int>(std::thread::hardware_concurrency());
    int p_cores    = get_performance_core_count();
    std::cout << "Hardware threads : " << total_hw << "\n";
    std::cout << "Performance cores: " << p_cores  << "\n";
    std::cout << "Resolution       : " << RENDER_WIDTH << " x " << RENDER_HEIGHT << "\n\n";

    simd::print_simd_diagnostics();

    SceneFactory factory;

    // ─── 1. Thread-scaling test (Scene 9 = Random Spheres ~100 objs) ───────
    std::cout << "\n=== Thread Scaling  (Scene 9 — Random Spheres, 50 spp) ===\n";
    std::cout << std::left  << std::setw(28) << "Scene"
              << std::right << std::setw(8)  << "Threads"
              << std::setw(10) << "Samples"
              << std::setw(11) << "Time"
              << std::setw(11) << "Rays/s"
              << std::setw(8)  << "Speedup"
              << "\n"
              << std::string(76, '-') << "\n";

    auto scene_bvh = factory.create_bvh_scene(9);
    Camera cam(glm::vec3(-2.0f, 1.5f, 1.0f),
               glm::vec3(0.0f, 0.0f, -3.0f),
               glm::vec3(0.0f, 1.0f, 0.0f),
               60.0f, ASPECT_RATIO, 0.1f, 4.5f);

    double baseline_time = 0.0;
    std::vector<Result> scaling_results;

    std::vector<int> thread_counts = {1, 2, 4, p_cores};
    // Deduplicate
    {
        std::vector<int> deduped;
        for (int t : thread_counts)
            if (std::find(deduped.begin(), deduped.end(), t) == deduped.end())
                deduped.push_back(t);
        thread_counts = deduped;
    }

    for (int t : thread_counts) {
        BenchConfig cfg;
        cfg.threads = t;
        cfg.samples = 50;
        cfg.scene_id = 9;

        double secs = render_scene(cfg, *scene_bvh, cam);
        double mrays = (RENDER_WIDTH * RENDER_HEIGHT * (double)cfg.samples) / secs / 1e6;
        if (t == 1) baseline_time = secs;
        double speedup = baseline_time / secs;

        Result r{ "Random Spheres (100+)", t, cfg.samples, secs, mrays, speedup };
        print_row(r);
        scaling_results.push_back(r);
    }

    // ─── 2. Scene complexity test (max P-cores, 50 spp) ─────────────────────
    std::cout << "\n=== Scene Complexity  (" << p_cores << " threads, 50 spp) ===\n";
    std::cout << std::left  << std::setw(28) << "Scene"
              << std::right << std::setw(8)  << "Threads"
              << std::setw(10) << "Samples"
              << std::setw(11) << "Time"
              << std::setw(11) << "Rays/s"
              << std::setw(8)  << "Speedup"
              << "\n"
              << std::string(76, '-') << "\n";

    std::vector<int> scene_ids = {1, 3, 6, 9, 10, 12};
    std::vector<Result> scene_results;

    for (int sid : scene_ids) {
        auto bvh = factory.create_bvh_scene(sid);
        BenchConfig cfg;
        cfg.threads  = p_cores;
        cfg.samples  = 50;
        cfg.scene_id = sid;

        double secs = render_scene(cfg, *bvh, cam);
        double mrays = (RENDER_WIDTH * RENDER_HEIGHT * (double)cfg.samples) / secs / 1e6;

        Result r{ SceneFactory::get_scene_name(sid), p_cores, cfg.samples, secs, mrays, 1.0 };
        print_row(r);
        scene_results.push_back(r);
    }

    // Annotate complexity speedup relative to scene 1
    if (!scene_results.empty()) {
        double baseline = scene_results[0].seconds;
        std::cout << "\n  (Slowdown relative to Scene 1 = baseline)\n";
        for (auto& r : scene_results) {
            std::cout << "  " << std::left << std::setw(30) << r.scene
                      << " -> " << std::fixed << std::setprecision(2)
                      << (r.seconds / baseline) << "x slower\n";
        }
    }

    // ─── 3. Sample count test (scene 3, max P-cores) ────────────────────────
    std::cout << "\n=== Sample Scaling  (Scene 3 — Classic, " << p_cores << " threads) ===\n";
    std::cout << std::left  << std::setw(28) << "Scene"
              << std::right << std::setw(8)  << "Threads"
              << std::setw(10) << "Samples"
              << std::setw(11) << "Time"
              << std::setw(11) << "Rays/s"
              << std::setw(8)  << "Speedup"
              << "\n"
              << std::string(76, '-') << "\n";

    auto scene3 = factory.create_bvh_scene(3);
    std::vector<int> spp_list = {10, 50, 100, 250};
    double spp_baseline = 0.0;
    for (int spp : spp_list) {
        BenchConfig cfg;
        cfg.threads  = p_cores;
        cfg.samples  = spp;
        cfg.scene_id = 3;

        double secs = render_scene(cfg, *scene3, cam);
        double mrays = (RENDER_WIDTH * RENDER_HEIGHT * (double)spp) / secs / 1e6;
        if (spp == 10) spp_baseline = secs;

        Result r{ "Classic 3-Sphere", p_cores, spp, secs, mrays, spp_baseline / secs };
        print_row(r);
    }

    std::cout << "\n========================================\n";
    std::cout << "  Benchmark Complete\n";
    std::cout << "========================================\n";
    return 0;
}
