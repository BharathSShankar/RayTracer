#pragma once

/**
 * @file SIMD.h
 * @brief SIMD optimizations and packet tracing for ray tracing on Apple Silicon (NEON)
 * 
 * This header provides:
 * 1. Proper GLM configuration for SIMD on M1/M2 Macs (ARM64 NEON)
 * 2. Ray packet structures for processing multiple rays at once
 * 3. SIMD-optimized intersection tests
 * 
 * IMPORTANT: This header must be included BEFORE any other GLM headers!
 */

// ============================================================================
// GLM SIMD Configuration for Apple Silicon (NEON)
// ============================================================================

// Force GLM to use aligned types (crucial for SIMD)
// This ensures vec4 is 16-byte aligned for NEON registers
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES

// Force usage of SIMD intrinsics
// GLM usually detects M1/NEON automatically, but this ensures it
#define GLM_FORCE_INTRINSICS

// Enable experimental features for better SIMD support
#define GLM_FORCE_SIMD_AVX // This is a misnomer - GLM will use NEON on ARM

// Include GLM headers after defines
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <array>
#include <cstdint>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <random>
#include <cfloat>

// Use FLT_MAX instead of infinity() when -ffast-math is enabled
#ifdef __FAST_MATH__
    #define SIMD_FLOAT_MAX FLT_MAX
#else
    #define SIMD_FLOAT_MAX std::numeric_limits<float>::infinity()
#endif

// ============================================================================
// SIMD Detection and Verification
// ============================================================================

namespace simd {

/**
 * @brief Check if GLM is using NEON SIMD optimizations
 * @return String describing the detected SIMD architecture
 */
inline const char* get_simd_info() {
    #if defined(GLM_ARCH) && (GLM_ARCH & GLM_ARCH_NEON_BIT)
        return "GLM is using NEON (ARM SIMD) optimizations";
    #elif defined(GLM_ARCH) && (GLM_ARCH & GLM_ARCH_SSE2_BIT)
        return "GLM is using SSE2 (x86 SIMD) optimizations";
    #elif defined(GLM_ARCH) && (GLM_ARCH & GLM_ARCH_AVX_BIT)
        return "GLM is using AVX (x86 SIMD) optimizations";
    #elif defined(GLM_ARCH) && (GLM_ARCH & GLM_ARCH_AVX2_BIT)
        return "GLM is using AVX2 (x86 SIMD) optimizations";
    #else
        return "GLM is NOT using SIMD optimizations";
    #endif
}

/**
 * @brief Print detailed SIMD diagnostics
 */
inline void print_simd_diagnostics() {
    std::cout << "\n========== SIMD Diagnostics ==========" << std::endl;
    std::cout << "SIMD Status: " << get_simd_info() << std::endl;
    
    // Check GLM alignment
    std::cout << "Alignment of glm::vec4: " << alignof(glm::vec4) << " bytes" << std::endl;
    std::cout << "Size of glm::vec4: " << sizeof(glm::vec4) << " bytes" << std::endl;
    std::cout << "Alignment of glm::vec3: " << alignof(glm::vec3) << " bytes" << std::endl;
    std::cout << "Size of glm::vec3: " << sizeof(glm::vec3) << " bytes" << std::endl;
    std::cout << "Alignment of glm::mat4: " << alignof(glm::mat4) << " bytes" << std::endl;
    
    // Check architecture
    #if defined(__aarch64__) || defined(_M_ARM64)
        std::cout << "Architecture: ARM64 (Apple Silicon / NEON)" << std::endl;
    #elif defined(__x86_64__) || defined(_M_X64)
        std::cout << "Architecture: x86_64 (Intel/AMD)" << std::endl;
    #else
        std::cout << "Architecture: Unknown" << std::endl;
    #endif
    
    // Check if aligned types are being used
    #ifdef GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
        std::cout << "GLM_FORCE_DEFAULT_ALIGNED_GENTYPES: Enabled" << std::endl;
    #else
        std::cout << "GLM_FORCE_DEFAULT_ALIGNED_GENTYPES: Disabled" << std::endl;
    #endif
    
    #ifdef GLM_FORCE_INTRINSICS
        std::cout << "GLM_FORCE_INTRINSICS: Enabled" << std::endl;
    #else
        std::cout << "GLM_FORCE_INTRINSICS: Disabled" << std::endl;
    #endif
    
    std::cout << "========================================\n" << std::endl;
}

/**
 * @brief Check if NEON is available at runtime
 */
inline bool is_neon_available() {
    #if defined(__aarch64__) || defined(_M_ARM64)
        return true;  // NEON is always available on ARM64
    #else
        return false;
    #endif
}

// ============================================================================
// Ray Packet - Process PACKET_SIZE rays at once using SIMD
// ============================================================================

/**
 * @brief Number of rays processed in a single packet
 * 
 * We use 4 rays per packet to match:
 * - NEON's 128-bit registers (4 x 32-bit floats)
 * - Cache line efficiency
 * - Typical 2x2 pixel blocks for coherent ray generation
 */
constexpr int PACKET_SIZE = 4;

/**
 * @brief Structure-of-Arrays (SoA) layout for ray packets
 * 
 * Instead of storing rays as an array of Ray structs (AoS),
 * we store each component separately for better SIMD utilization.
 * 
 * Memory layout:
 * origins_x:    [ray0.ox, ray1.ox, ray2.ox, ray3.ox]
 * origins_y:    [ray0.oy, ray1.oy, ray2.oy, ray3.oy]
 * origins_z:    [ray0.oz, ray1.oz, ray2.oz, ray3.oz]
 * directions_x: [ray0.dx, ray1.dx, ray2.dx, ray3.dx]
 * directions_y: [ray0.dy, ray1.dy, ray2.dy, ray3.dy]
 * directions_z: [ray0.dz, ray1.dz, ray2.dz, ray3.dz]
 */
struct alignas(16) RayPacket {
    // Ray origins (SoA layout)
    alignas(16) float origins_x[PACKET_SIZE];
    alignas(16) float origins_y[PACKET_SIZE];
    alignas(16) float origins_z[PACKET_SIZE];
    
    // Ray directions (SoA layout)
    alignas(16) float directions_x[PACKET_SIZE];
    alignas(16) float directions_y[PACKET_SIZE];
    alignas(16) float directions_z[PACKET_SIZE];
    
    // Precomputed inverse directions for AABB intersection
    alignas(16) float inv_directions_x[PACKET_SIZE];
    alignas(16) float inv_directions_y[PACKET_SIZE];
    alignas(16) float inv_directions_z[PACKET_SIZE];
    
    // Signs of direction components (for AABB intersection)
    int sign_x[PACKET_SIZE];
    int sign_y[PACKET_SIZE];
    int sign_z[PACKET_SIZE];
    
    // Active mask - which rays in the packet are still active
    alignas(16) uint32_t active_mask[PACKET_SIZE];
    
    // Number of active rays
    int active_count;
    
    /**
     * @brief Default constructor - initialize all rays as inactive
     */
    RayPacket() : active_count(0) {
        for (int i = 0; i < PACKET_SIZE; ++i) {
            active_mask[i] = 0;
        }
    }
    
    /**
     * @brief Set a ray in the packet
     * @param index Ray index (0 to PACKET_SIZE-1)
     * @param origin Ray origin
     * @param direction Ray direction (should be normalized)
     */
    void set_ray(int index, const glm::vec3& origin, const glm::vec3& direction) {
        origins_x[index] = origin.x;
        origins_y[index] = origin.y;
        origins_z[index] = origin.z;
        
        directions_x[index] = direction.x;
        directions_y[index] = direction.y;
        directions_z[index] = direction.z;
        
        // Precompute inverse directions
        inv_directions_x[index] = 1.0f / direction.x;
        inv_directions_y[index] = 1.0f / direction.y;
        inv_directions_z[index] = 1.0f / direction.z;
        
        // Precompute signs
        sign_x[index] = direction.x < 0 ? 1 : 0;
        sign_y[index] = direction.y < 0 ? 1 : 0;
        sign_z[index] = direction.z < 0 ? 1 : 0;
        
        active_mask[index] = 0xFFFFFFFF;
        active_count++;
    }
    
    /**
     * @brief Get the origin of a ray in the packet as glm::vec3
     */
    glm::vec3 get_origin(int index) const {
        return glm::vec3(origins_x[index], origins_y[index], origins_z[index]);
    }
    
    /**
     * @brief Get the direction of a ray in the packet as glm::vec3
     */
    glm::vec3 get_direction(int index) const {
        return glm::vec3(directions_x[index], directions_y[index], directions_z[index]);
    }
    
    /**
     * @brief Compute the point along a ray at parameter t
     */
    glm::vec3 at(int index, float t) const {
        return glm::vec3(
            origins_x[index] + t * directions_x[index],
            origins_y[index] + t * directions_y[index],
            origins_z[index] + t * directions_z[index]
        );
    }
    
    /**
     * @brief Check if any ray in the packet is active
     */
    bool any_active() const {
        return active_count > 0;
    }
    
    /**
     * @brief Check if a specific ray is active
     */
    bool is_active(int index) const {
        return active_mask[index] != 0;
    }
    
    /**
     * @brief Deactivate a ray
     */
    void deactivate(int index) {
        if (active_mask[index] != 0) {
            active_mask[index] = 0;
            active_count--;
        }
    }
};

/**
 * @brief Hit record for a single ray in a packet
 */
struct PacketHitRecord {
    float t;
    glm::vec3 point;
    glm::vec3 normal;
    bool front_face;
    bool hit;
    
    PacketHitRecord() : t(SIMD_FLOAT_MAX), hit(false) {}
};

/**
 * @brief Hit records for an entire packet
 */
struct PacketHitRecords {
    alignas(16) float t[PACKET_SIZE];
    
    // Hit point components (SoA)
    alignas(16) float point_x[PACKET_SIZE];
    alignas(16) float point_y[PACKET_SIZE];
    alignas(16) float point_z[PACKET_SIZE];
    
    // Normal components (SoA)
    alignas(16) float normal_x[PACKET_SIZE];
    alignas(16) float normal_y[PACKET_SIZE];
    alignas(16) float normal_z[PACKET_SIZE];
    
    // Hit flags
    alignas(16) uint32_t hit_mask[PACKET_SIZE];
    alignas(16) uint32_t front_face[PACKET_SIZE];
    
    // Material index (for packet processing)
    int material_index[PACKET_SIZE];
    
    PacketHitRecords() {
        for (int i = 0; i < PACKET_SIZE; ++i) {
            t[i] = SIMD_FLOAT_MAX;
            hit_mask[i] = 0;
            front_face[i] = 0;
            material_index[i] = -1;
        }
    }
    
    /**
     * @brief Get hit record for a specific ray
     */
    PacketHitRecord get_record(int index) const {
        PacketHitRecord rec;
        rec.t = t[index];
        rec.point = glm::vec3(point_x[index], point_y[index], point_z[index]);
        rec.normal = glm::vec3(normal_x[index], normal_y[index], normal_z[index]);
        rec.front_face = front_face[index] != 0;
        rec.hit = hit_mask[index] != 0;
        return rec;
    }
    
    /**
     * @brief Set hit record for a specific ray
     */
    void set_record(int index, float t_val, const glm::vec3& point, 
                    const glm::vec3& normal, bool is_front_face, int mat_idx) {
        t[index] = t_val;
        point_x[index] = point.x;
        point_y[index] = point.y;
        point_z[index] = point.z;
        normal_x[index] = normal.x;
        normal_y[index] = normal.y;
        normal_z[index] = normal.z;
        front_face[index] = is_front_face ? 0xFFFFFFFF : 0;
        hit_mask[index] = 0xFFFFFFFF;
        material_index[index] = mat_idx;
    }
    
    /**
     * @brief Check if any ray hit
     */
    bool any_hit() const {
        for (int i = 0; i < PACKET_SIZE; ++i) {
            if (hit_mask[i]) return true;
        }
        return false;
    }
};

// ============================================================================
// SIMD-Optimized AABB Intersection for Packets
// ============================================================================

/**
 * @brief SIMD-optimized AABB bounds storage for faster intersection
 * 
 * Stores bounds as an array [min, max] for each axis to enable
 * branchless intersection using direction signs
 */
struct alignas(16) SIMDAABBBounds {
    // bounds[0] = min, bounds[1] = max for each axis
    alignas(16) float bounds_x[2];
    alignas(16) float bounds_y[2];
    alignas(16) float bounds_z[2];
    
    SIMDAABBBounds() = default;
    
    SIMDAABBBounds(const glm::vec3& min_pt, const glm::vec3& max_pt) {
        bounds_x[0] = min_pt.x;
        bounds_x[1] = max_pt.x;
        bounds_y[0] = min_pt.y;
        bounds_y[1] = max_pt.y;
        bounds_z[0] = min_pt.z;
        bounds_z[1] = max_pt.z;
    }
};

/**
 * @brief Test ray packet against AABB using SIMD-friendly scalar code
 * 
 * This function tests all rays in the packet against a single AABB.
 * Returns a bitmask indicating which rays hit the box.
 * 
 * The algorithm uses the slab method, processing each axis:
 * 1. Compute t values for near and far planes
 * 2. Update the valid interval [t_min, t_max]
 * 3. Ray misses if interval becomes invalid (t_min > t_max)
 * 
 * @param packet The ray packet to test
 * @param bounds The AABB bounds in SIMD-friendly format
 * @param t_min Array of minimum valid t values (per ray)
 * @param t_max Array of maximum valid t values (per ray)
 * @return Bitmask of which rays hit the AABB
 */
inline uint32_t intersect_aabb_packet(
    const RayPacket& packet,
    const SIMDAABBBounds& bounds,
    const float* t_min,
    const float* t_max)
{
    uint32_t result_mask = 0;
    
    // Process each ray - compiler will auto-vectorize this
    for (int i = 0; i < PACKET_SIZE; ++i) {
        if (!packet.active_mask[i]) continue;
        
        // Get bounds based on ray direction sign
        float t_near_x = (bounds.bounds_x[packet.sign_x[i]] - packet.origins_x[i]) * packet.inv_directions_x[i];
        float t_far_x = (bounds.bounds_x[1 - packet.sign_x[i]] - packet.origins_x[i]) * packet.inv_directions_x[i];
        
        float t_near_y = (bounds.bounds_y[packet.sign_y[i]] - packet.origins_y[i]) * packet.inv_directions_y[i];
        float t_far_y = (bounds.bounds_y[1 - packet.sign_y[i]] - packet.origins_y[i]) * packet.inv_directions_y[i];
        
        float t_near_z = (bounds.bounds_z[packet.sign_z[i]] - packet.origins_z[i]) * packet.inv_directions_z[i];
        float t_far_z = (bounds.bounds_z[1 - packet.sign_z[i]] - packet.origins_z[i]) * packet.inv_directions_z[i];
        
        // Find the largest t_near and smallest t_far
        float t_enter = std::max({t_near_x, t_near_y, t_near_z, t_min[i]});
        float t_exit = std::min({t_far_x, t_far_y, t_far_z, t_max[i]});
        
        // Ray hits if t_enter <= t_exit
        if (t_enter <= t_exit) {
            result_mask |= (1u << i);
        }
    }
    
    return result_mask;
}

/**
 * @brief Test single ray against AABB (for fallback scalar path)
 */
inline bool intersect_aabb_scalar(
    const glm::vec3& origin,
    const glm::vec3& inv_direction,
    const glm::vec3& min_pt,
    const glm::vec3& max_pt,
    float t_min,
    float t_max)
{
    for (int axis = 0; axis < 3; ++axis) {
        float t0 = (min_pt[axis] - origin[axis]) * inv_direction[axis];
        float t1 = (max_pt[axis] - origin[axis]) * inv_direction[axis];
        
        if (inv_direction[axis] < 0.0f) {
            std::swap(t0, t1);
        }
        
        t_min = std::max(t0, t_min);
        t_max = std::min(t1, t_max);
        
        if (t_max <= t_min) {
            return false;
        }
    }
    return true;
}

// ============================================================================
// SIMD-Optimized Sphere Intersection for Packets
// ============================================================================

/**
 * @brief Sphere data in SIMD-friendly format
 */
struct alignas(16) SIMDSphere {
    alignas(16) float center_x;
    alignas(16) float center_y;
    alignas(16) float center_z;
    alignas(16) float radius;
    alignas(16) float radius_sq;
    int material_index;
    
    SIMDSphere() = default;
    
    SIMDSphere(const glm::vec3& center, float r, int mat_idx = -1) 
        : center_x(center.x), center_y(center.y), center_z(center.z),
          radius(r), radius_sq(r * r), material_index(mat_idx) {}
};

/**
 * @brief Test ray packet against sphere using optimized scalar code
 * 
 * Uses the quadratic formula to solve ray-sphere intersection:
 * |P(t) - C|² = r²
 * |O + tD - C|² = r²
 * 
 * Where:
 * - O = ray origin
 * - D = ray direction
 * - C = sphere center
 * - r = sphere radius
 * 
 * Expanding gives: t²(D·D) + 2t(D·(O-C)) + (O-C)·(O-C) - r² = 0
 * 
 * @param packet The ray packet to test
 * @param sphere The sphere to test against
 * @param t_min Array of minimum valid t values
 * @param t_max Array of maximum valid t values (updated on hit)
 * @param records Hit records to update
 * @return Bitmask of which rays hit the sphere
 */
inline uint32_t intersect_sphere_packet(
    const RayPacket& packet,
    const SIMDSphere& sphere,
    const float* t_min,
    float* t_max,
    PacketHitRecords& records)
{
    uint32_t hit_mask = 0;
    
    // Process each ray
    for (int i = 0; i < PACKET_SIZE; ++i) {
        if (!packet.active_mask[i]) continue;
        
        // Compute oc = origin - center
        float oc_x = packet.origins_x[i] - sphere.center_x;
        float oc_y = packet.origins_y[i] - sphere.center_y;
        float oc_z = packet.origins_z[i] - sphere.center_z;
        
        // a = dot(direction, direction)
        float a = packet.directions_x[i] * packet.directions_x[i] +
                  packet.directions_y[i] * packet.directions_y[i] +
                  packet.directions_z[i] * packet.directions_z[i];
        
        // b = dot(oc, direction)
        float b = oc_x * packet.directions_x[i] +
                  oc_y * packet.directions_y[i] +
                  oc_z * packet.directions_z[i];
        
        // c = dot(oc, oc) - radius²
        float c = oc_x * oc_x + oc_y * oc_y + oc_z * oc_z - sphere.radius_sq;
        
        // discriminant = b² - ac
        float discriminant = b * b - a * c;
        
        if (discriminant < 0.0f) continue;
        
        float sqrt_discriminant = std::sqrt(discriminant);
        
        // Find nearest valid root
        float root = (-b - sqrt_discriminant) / a;
        
        if (root < t_min[i] || root > t_max[i]) {
            root = (-b + sqrt_discriminant) / a;
            if (root < t_min[i] || root > t_max[i]) {
                continue;
            }
        }
        
        // We have a hit!
        hit_mask |= (1u << i);
        t_max[i] = root;
        
        // Compute hit point
        float hit_x = packet.origins_x[i] + root * packet.directions_x[i];
        float hit_y = packet.origins_y[i] + root * packet.directions_y[i];
        float hit_z = packet.origins_z[i] + root * packet.directions_z[i];
        
        // Compute outward normal
        float inv_radius = 1.0f / sphere.radius;
        float normal_x = (hit_x - sphere.center_x) * inv_radius;
        float normal_y = (hit_y - sphere.center_y) * inv_radius;
        float normal_z = (hit_z - sphere.center_z) * inv_radius;
        
        // Determine front face
        float dot_dir_normal = packet.directions_x[i] * normal_x +
                               packet.directions_y[i] * normal_y +
                               packet.directions_z[i] * normal_z;
        bool is_front_face = dot_dir_normal < 0.0f;
        
        // Flip normal if back face
        if (!is_front_face) {
            normal_x = -normal_x;
            normal_y = -normal_y;
            normal_z = -normal_z;
        }
        
        records.set_record(i, root,
                          glm::vec3(hit_x, hit_y, hit_z),
                          glm::vec3(normal_x, normal_y, normal_z),
                          is_front_face,
                          sphere.material_index);
    }
    
    return hit_mask;
}

// ============================================================================
// SIMD-Optimized Triangle Intersection for Packets
// ============================================================================

/**
 * @brief Triangle data in SIMD-friendly format using Möller–Trumbore algorithm
 */
struct alignas(16) SIMDTriangle {
    // Vertex 0
    alignas(16) float v0_x, v0_y, v0_z;
    // Edge 1 = v1 - v0
    alignas(16) float edge1_x, edge1_y, edge1_z;
    // Edge 2 = v2 - v0
    alignas(16) float edge2_x, edge2_y, edge2_z;
    // Precomputed normal
    alignas(16) float normal_x, normal_y, normal_z;
    
    int material_index;
    
    SIMDTriangle() = default;
    
    SIMDTriangle(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, int mat_idx = -1) {
        v0_x = v0.x; v0_y = v0.y; v0_z = v0.z;
        
        glm::vec3 e1 = v1 - v0;
        glm::vec3 e2 = v2 - v0;
        
        edge1_x = e1.x; edge1_y = e1.y; edge1_z = e1.z;
        edge2_x = e2.x; edge2_y = e2.y; edge2_z = e2.z;
        
        glm::vec3 n = glm::normalize(glm::cross(e1, e2));
        normal_x = n.x; normal_y = n.y; normal_z = n.z;
        
        material_index = mat_idx;
    }
};

/**
 * @brief Test ray packet against triangle using Möller–Trumbore algorithm
 */
inline uint32_t intersect_triangle_packet(
    const RayPacket& packet,
    const SIMDTriangle& tri,
    const float* t_min,
    float* t_max,
    PacketHitRecords& records)
{
    uint32_t hit_mask = 0;
    constexpr float EPSILON = 1e-7f;
    
    for (int i = 0; i < PACKET_SIZE; ++i) {
        if (!packet.active_mask[i]) continue;
        
        // h = cross(direction, edge2)
        float h_x = packet.directions_y[i] * tri.edge2_z - packet.directions_z[i] * tri.edge2_y;
        float h_y = packet.directions_z[i] * tri.edge2_x - packet.directions_x[i] * tri.edge2_z;
        float h_z = packet.directions_x[i] * tri.edge2_y - packet.directions_y[i] * tri.edge2_x;
        
        // a = dot(edge1, h)
        float a = tri.edge1_x * h_x + tri.edge1_y * h_y + tri.edge1_z * h_z;
        
        // Ray is parallel to triangle
        if (std::abs(a) < EPSILON) continue;
        
        float f = 1.0f / a;
        
        // s = origin - v0
        float s_x = packet.origins_x[i] - tri.v0_x;
        float s_y = packet.origins_y[i] - tri.v0_y;
        float s_z = packet.origins_z[i] - tri.v0_z;
        
        // u = f * dot(s, h)
        float u = f * (s_x * h_x + s_y * h_y + s_z * h_z);
        
        if (u < 0.0f || u > 1.0f) continue;
        
        // q = cross(s, edge1)
        float q_x = s_y * tri.edge1_z - s_z * tri.edge1_y;
        float q_y = s_z * tri.edge1_x - s_x * tri.edge1_z;
        float q_z = s_x * tri.edge1_y - s_y * tri.edge1_x;
        
        // v = f * dot(direction, q)
        float v = f * (packet.directions_x[i] * q_x + 
                       packet.directions_y[i] * q_y + 
                       packet.directions_z[i] * q_z);
        
        if (v < 0.0f || u + v > 1.0f) continue;
        
        // t = f * dot(edge2, q)
        float t = f * (tri.edge2_x * q_x + tri.edge2_y * q_y + tri.edge2_z * q_z);
        
        if (t < t_min[i] || t > t_max[i]) continue;
        
        // Hit!
        hit_mask |= (1u << i);
        t_max[i] = t;
        
        // Compute hit point
        float hit_x = packet.origins_x[i] + t * packet.directions_x[i];
        float hit_y = packet.origins_y[i] + t * packet.directions_y[i];
        float hit_z = packet.origins_z[i] + t * packet.directions_z[i];
        
        // Determine front face
        float dot_dir_normal = packet.directions_x[i] * tri.normal_x +
                               packet.directions_y[i] * tri.normal_y +
                               packet.directions_z[i] * tri.normal_z;
        bool is_front_face = dot_dir_normal < 0.0f;
        
        // Use normal (flip if back face)
        float nx = is_front_face ? tri.normal_x : -tri.normal_x;
        float ny = is_front_face ? tri.normal_y : -tri.normal_y;
        float nz = is_front_face ? tri.normal_z : -tri.normal_z;
        
        records.set_record(i, t,
                          glm::vec3(hit_x, hit_y, hit_z),
                          glm::vec3(nx, ny, nz),
                          is_front_face,
                          tri.material_index);
    }
    
    return hit_mask;
}

// ============================================================================
// SIMD-Optimized Plane Intersection for Packets
// ============================================================================

/**
 * @brief Plane data in SIMD-friendly format
 * Plane equation: dot(normal, point) = d
 */
struct alignas(16) SIMDPlane {
    alignas(16) float normal_x, normal_y, normal_z;
    alignas(16) float d;  // Distance from origin
    int material_index;
    
    SIMDPlane() = default;
    
    SIMDPlane(const glm::vec3& point, const glm::vec3& normal, int mat_idx = -1) {
        glm::vec3 n = glm::normalize(normal);
        normal_x = n.x;
        normal_y = n.y;
        normal_z = n.z;
        d = glm::dot(n, point);
        material_index = mat_idx;
    }
};

/**
 * @brief Test ray packet against plane
 */
inline uint32_t intersect_plane_packet(
    const RayPacket& packet,
    const SIMDPlane& plane,
    const float* t_min,
    float* t_max,
    PacketHitRecords& records)
{
    uint32_t hit_mask = 0;
    constexpr float EPSILON = 1e-7f;
    
    for (int i = 0; i < PACKET_SIZE; ++i) {
        if (!packet.active_mask[i]) continue;
        
        // denom = dot(direction, normal)
        float denom = packet.directions_x[i] * plane.normal_x +
                      packet.directions_y[i] * plane.normal_y +
                      packet.directions_z[i] * plane.normal_z;
        
        // Ray parallel to plane
        if (std::abs(denom) < EPSILON) continue;
        
        // t = (d - dot(origin, normal)) / denom
        float t = (plane.d - (packet.origins_x[i] * plane.normal_x +
                              packet.origins_y[i] * plane.normal_y +
                              packet.origins_z[i] * plane.normal_z)) / denom;
        
        if (t < t_min[i] || t > t_max[i]) continue;
        
        // Hit!
        hit_mask |= (1u << i);
        t_max[i] = t;
        
        // Compute hit point
        float hit_x = packet.origins_x[i] + t * packet.directions_x[i];
        float hit_y = packet.origins_y[i] + t * packet.directions_y[i];
        float hit_z = packet.origins_z[i] + t * packet.directions_z[i];
        
        // Determine front face
        bool is_front_face = denom < 0.0f;
        
        float nx = is_front_face ? plane.normal_x : -plane.normal_x;
        float ny = is_front_face ? plane.normal_y : -plane.normal_y;
        float nz = is_front_face ? plane.normal_z : -plane.normal_z;
        
        records.set_record(i, t,
                          glm::vec3(hit_x, hit_y, hit_z),
                          glm::vec3(nx, ny, nz),
                          is_front_face,
                          plane.material_index);
    }
    
    return hit_mask;
}

// ============================================================================
// Packet Generation Utilities
// ============================================================================

/**
 * @brief Generate a 2x2 ray packet for coherent sampling
 * 
 * Creates rays for a 2x2 pixel block, which tends to have similar directions
 * and thus benefits from packet tracing through BVH.
 * 
 * Layout:
 * [0] [1]
 * [2] [3]
 * 
 * @param packet Output ray packet
 * @param base_x X coordinate of top-left pixel
 * @param base_y Y coordinate of top-left pixel
 * @param width Image width
 * @param height Image height
 * @param get_ray_func Function to generate ray from (u, v) coordinates
 */
template<typename GetRayFunc>
inline void generate_2x2_packet(
    RayPacket& packet,
    int base_x, int base_y,
    int width, int height,
    GetRayFunc get_ray_func)
{
    packet = RayPacket();  // Reset packet
    
    for (int dy = 0; dy < 2; ++dy) {
        for (int dx = 0; dx < 2; ++dx) {
            int idx = dy * 2 + dx;
            int px = base_x + dx;
            int py = base_y + dy;
            
            if (px < width && py < height) {
                float u = static_cast<float>(px) / (width - 1);
                float v = static_cast<float>(height - 1 - py) / (height - 1);
                
                auto [origin, direction] = get_ray_func(u, v);
                packet.set_ray(idx, origin, direction);
            }
        }
    }
}

/**
 * @brief Generate a packet with jittered samples for antialiasing
 */
template<typename GetRayFunc, typename RNG>
inline void generate_jittered_packet(
    RayPacket& packet,
    int px, int py,
    int width, int height,
    GetRayFunc get_ray_func,
    RNG& rng)
{
    packet = RayPacket();
    
    std::uniform_real_distribution<float> dis(0.0f, 1.0f);
    
    // Generate 4 jittered samples within the pixel
    for (int i = 0; i < PACKET_SIZE; ++i) {
        float jitter_x = dis(rng);
        float jitter_y = dis(rng);
        
        float u = (static_cast<float>(px) + jitter_x) / (width - 1);
        float v = (static_cast<float>(height - 1 - py) + jitter_y) / (height - 1);
        
        auto [origin, direction] = get_ray_func(u, v);
        packet.set_ray(i, origin, direction);
    }
}

} // namespace simd
