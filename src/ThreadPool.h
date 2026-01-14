#pragma once

#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <queue>
#include <cstdint>
#include <algorithm>

// Apple Silicon specific: Request performance cores and detect P-core count
#ifdef __APPLE__
#include <pthread.h>
#include <sys/qos.h>
#include <sys/sysctl.h>
#endif

// Cache line size for padding
// Apple Silicon (M1/M2/M3) uses 128-byte cache lines, Intel/AMD uses 64 bytes
#ifdef __APPLE__
constexpr size_t CACHE_LINE_SIZE = 128;
#else
constexpr size_t CACHE_LINE_SIZE = 64;
#endif

/**
 * @brief Get the number of Performance cores (P-cores) on the system
 * On Apple Silicon, this excludes efficiency cores which are much slower
 * On other systems, returns total hardware threads
 */
inline int get_performance_core_count() {
#ifdef __APPLE__
    int p_cores = 0;
    size_t size = sizeof(p_cores);
    
    // Try to get performance core count (macOS 12+)
    if (sysctlbyname("hw.perflevel0.physicalcpu", &p_cores, &size, nullptr, 0) == 0 && p_cores > 0) {
        return p_cores;
    }
    
    // Fallback: use half of total cores as estimate
    int total_cores = static_cast<int>(std::thread::hardware_concurrency());
    return std::max(1, total_cores / 2);
#else
    return static_cast<int>(std::thread::hardware_concurrency());
#endif
}

/**
 * @brief Yield hint for ARM processors
 * Prevents wasteful spinning and allows other threads to run
 */
inline void cpu_yield() {
#if defined(__arm__) || defined(__aarch64__) || defined(_M_ARM64)
    // ARM yield instruction - tells CPU we're in a spin-wait
    __builtin_arm_yield();
#elif defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    // x86 pause instruction
    __builtin_ia32_pause();
#else
    std::this_thread::yield();
#endif
}

/**
 * @brief Padded atomic to avoid false sharing between threads
 * Each atomic is aligned to its own cache line (128 bytes on Apple Silicon)
 */
template<typename T>
struct PaddedAtomic {
    alignas(CACHE_LINE_SIZE) std::atomic<T> value{};
    
    PaddedAtomic() = default;
    PaddedAtomic(T initial) : value(initial) {}
    
    T load(std::memory_order order = std::memory_order_seq_cst) const {
        return value.load(order);
    }
    
    void store(T desired, std::memory_order order = std::memory_order_seq_cst) {
        value.store(desired, order);
    }
    
    T fetch_add(T arg, std::memory_order order = std::memory_order_seq_cst) {
        return value.fetch_add(arg, order);
    }
    
    bool compare_exchange_weak(T& expected, T desired,
                               std::memory_order success = std::memory_order_seq_cst,
                               std::memory_order failure = std::memory_order_seq_cst) {
        return value.compare_exchange_weak(expected, desired, success, failure);
    }
};

/**
 * @brief Represents a tile (rectangular region) of the image to render
 */
struct Tile {
    int x_start, y_start;  // Top-left corner
    int x_end, y_end;      // Bottom-right corner (exclusive)
    int tile_index;        // For debugging/progress tracking
};

/**
 * @brief Context for rendering containing the pixel buffer and metadata
 * Designed to avoid false sharing with proper alignment
 */
struct RenderContext {
    // Pixel buffer - each pixel is RGB (3 floats)
    std::vector<float> pixel_buffer;
    
    // Image dimensions
    int width;
    int height;
    
    // Tile configuration
    int tile_width;
    int tile_height;
    int tiles_x;
    int tiles_y;
    int total_tiles;
    
    // Progress tracking - each on its own cache line to avoid false sharing
    alignas(CACHE_LINE_SIZE) std::atomic<int> tiles_completed{0};
    alignas(CACHE_LINE_SIZE) std::atomic<int> next_tile{0};
    
    RenderContext(int w, int h, int tw = 32, int th = 32) 
        : width(w), height(h), tile_width(tw), tile_height(th) {
        
        // Allocate pixel buffer (3 floats per pixel: RGB)
        pixel_buffer.resize(width * height * 3, 0.0f);
        
        // Calculate tile grid
        tiles_x = (width + tile_width - 1) / tile_width;
        tiles_y = (height + tile_height - 1) / tile_height;
        total_tiles = tiles_x * tiles_y;
    }
    
    void reset() {
        std::fill(pixel_buffer.begin(), pixel_buffer.end(), 0.0f);
        tiles_completed.store(0, std::memory_order_relaxed);
        next_tile.store(0, std::memory_order_relaxed);
    }
    
    /**
     * @brief Get the next tile to render (thread-safe)
     * @return Tile info, or tile with index -1 if all tiles claimed
     */
    Tile get_next_tile() {
        // Use seq_cst for correctness on ARM's weak memory model
        int tile_idx = next_tile.fetch_add(1, std::memory_order_seq_cst);
        
        if (tile_idx >= total_tiles) {
            return Tile{0, 0, 0, 0, -1};  // Invalid tile
        }
        
        int tile_y = tile_idx / tiles_x;
        int tile_x = tile_idx % tiles_x;
        
        Tile tile;
        tile.tile_index = tile_idx;
        tile.x_start = tile_x * tile_width;
        tile.y_start = tile_y * tile_height;
        tile.x_end = std::min(tile.x_start + tile_width, width);
        tile.y_end = std::min(tile.y_start + tile_height, height);
        
        return tile;
    }
    
    void mark_tile_complete() {
        tiles_completed.fetch_add(1, std::memory_order_seq_cst);
    }
    
    float get_progress() const {
        return static_cast<float>(tiles_completed.load(std::memory_order_seq_cst)) / total_tiles;
    }
    
    /**
     * @brief Set pixel color in the buffer (thread-safe for non-overlapping tiles)
     */
    void set_pixel(int x, int y, float r, float g, float b) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        int idx = (y * width + x) * 3;
        pixel_buffer[idx + 0] = r;
        pixel_buffer[idx + 1] = g;
        pixel_buffer[idx + 2] = b;
    }
    
    /**
     * @brief Get pixel color from the buffer
     */
    void get_pixel(int x, int y, float& r, float& g, float& b) const {
        if (x < 0 || x >= width || y < 0 || y >= height) {
            r = g = b = 0.0f;
            return;
        }
        int idx = (y * width + x) * 3;
        r = pixel_buffer[idx + 0];
        g = pixel_buffer[idx + 1];
        b = pixel_buffer[idx + 2];
    }
};

/**
 * @brief Thread pool for parallel rendering
 * Uses a work-stealing tile queue for load balancing
 * Optimized for Apple Silicon hybrid architecture
 */
class ThreadPool {
private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    
    std::mutex queue_mutex;
    std::condition_variable condition;
    std::condition_variable completion_condition;
    
    // Each on its own cache line to prevent false sharing
    alignas(CACHE_LINE_SIZE) std::atomic<bool> stop{false};
    alignas(CACHE_LINE_SIZE) std::atomic<int> active_tasks{0};
    alignas(CACHE_LINE_SIZE) std::atomic<int> pending_tasks{0};
    
public:
    explicit ThreadPool(size_t num_threads) {
        for (size_t i = 0; i < num_threads; ++i) {
            workers.emplace_back([this] {
                // Apple Silicon: Request performance cores (P-cores)
                // QOS_CLASS_USER_INTERACTIVE has highest priority and uses P-cores
#ifdef __APPLE__
                pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
                while (true) {
                    std::function<void()> task;
                    
                    {
                        std::unique_lock<std::mutex> lock(queue_mutex);
                        // Use proper OS sleep via condition variable (not spinlock)
                        condition.wait(lock, [this] {
                            return stop.load(std::memory_order_seq_cst) || !tasks.empty();
                        });
                        
                        if (stop.load(std::memory_order_seq_cst) && tasks.empty()) {
                            return;
                        }
                        
                        task = std::move(tasks.front());
                        tasks.pop();
                    }
                    
                    active_tasks.fetch_add(1, std::memory_order_seq_cst);
                    task();
                    active_tasks.fetch_add(-1, std::memory_order_seq_cst);
                    
                    if (pending_tasks.fetch_add(-1, std::memory_order_acq_rel) == 1) {
                        completion_condition.notify_all();
                    }
                }
            });
        }
    }
    
    ~ThreadPool() {
        stop.store(true, std::memory_order_seq_cst);
        condition.notify_all();
        for (auto& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
    
    // Non-copyable
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    
    /**
     * @brief Submit a task to the thread pool
     */
    template<typename F>
    void submit(F&& task) {
        pending_tasks.fetch_add(1, std::memory_order_seq_cst);
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            tasks.emplace(std::forward<F>(task));
        }
        condition.notify_one();
    }
    
    /**
     * @brief Wait for all submitted tasks to complete
     * Uses proper OS-level sleep (not spinlock)
     */
    void wait() {
        std::unique_lock<std::mutex> lock(queue_mutex);
        completion_condition.wait(lock, [this] {
            return pending_tasks.load(std::memory_order_seq_cst) == 0;
        });
    }
    
    size_t thread_count() const {
        return workers.size();
    }
};

/**
 * @brief Tile-based renderer that uses ThreadPool for parallel execution
 */
class TileRenderer {
private:
    ThreadPool& pool;
    RenderContext& context;
    
public:
    TileRenderer(ThreadPool& pool, RenderContext& context)
        : pool(pool), context(context) {}
    
    /**
     * @brief Render all tiles using the thread pool
     * @param render_tile_func Function to render a single tile: void(const Tile&, RenderContext&)
     */
    template<typename RenderFunc>
    void render(RenderFunc&& render_tile_func) {
        context.reset();
        
        // Submit one task per thread - each will grab tiles until done
        // This is better than submitting one task per tile (less queue contention)
        for (size_t i = 0; i < pool.thread_count(); ++i) {
            pool.submit([this, render_tile_func]() {
                while (true) {
                    Tile tile = context.get_next_tile();
                    if (tile.tile_index < 0) break;  // No more tiles
                    
                    render_tile_func(tile, context);
                    context.mark_tile_complete();
                }
            });
        }
        
        pool.wait();
    }
};
