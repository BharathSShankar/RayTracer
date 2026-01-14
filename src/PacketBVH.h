#pragma once

/**
 * @file PacketBVH.h
 * @brief BVH traversal optimized for ray packets
 * 
 * This header provides packet-based BVH traversal for improved performance
 * through SIMD utilization and coherent ray processing.
 */

#include "SIMD.h"
#include "AABB.h"
#include "Hittable.h"
#include "Material.h"
#include <vector>
#include <memory>
#include <stack>
#include <algorithm>
#include <iostream>

namespace simd {

// ============================================================================
// Packet-Optimized BVH Node
// ============================================================================

/**
 * @brief BVH node optimized for packet traversal
 * 
 * Uses SIMD-friendly AABB bounds and supports both packet and single-ray traversal.
 */
class PacketBVHNode {
public:
    SIMDAABBBounds bounds;           // SIMD-friendly bounds
    AABB aabb;                        // Original AABB for single ray fallback
    
    // Child pointers (nullptr for leaf nodes)
    std::shared_ptr<PacketBVHNode> left;
    std::shared_ptr<PacketBVHNode> right;
    
    // For leaf nodes - stores the hittable object
    std::shared_ptr<Hittable> object;
    
    // Precomputed data for different primitive types (for packet intersection)
    bool is_sphere = false;
    SIMDSphere sphere_data;
    
    bool is_triangle = false; 
    SIMDTriangle triangle_data;
    
    bool is_plane = false;
    SIMDPlane plane_data;
    
    int object_index = -1;      // Index into external object array
    int material_index = -1;    // Material index for packet processing
    
    bool is_leaf() const { return object != nullptr; }
    
    PacketBVHNode() = default;
};

/**
 * @brief BVH optimized for packet traversal
 * 
 * Features:
 * - SIMD-friendly node layout
 * - Packet traversal with early termination
 * - Fallback to single-ray traversal
 * - Material index tracking for deferred shading
 */
class PacketBVH {
private:
    std::shared_ptr<PacketBVHNode> root;
    std::vector<std::shared_ptr<Hittable>> objects;
    std::vector<std::shared_ptr<Material>> materials;
    std::vector<std::shared_ptr<Hittable>> unbounded_objects;  // Objects without bounds
    
    int node_count = 0;
    int leaf_count = 0;
    int max_depth = 0;
    
public:
    PacketBVH() = default;
    
    /**
     * @brief Build packet BVH from a list of objects
     */
    PacketBVH(const std::vector<std::shared_ptr<Hittable>>& src_objects) {
        std::vector<std::shared_ptr<Hittable>> bounded_objects;
        
        // Separate bounded and unbounded objects
        for (const auto& obj : src_objects) {
            AABB temp_box;
            if (obj->bounding_box(temp_box)) {
                bounded_objects.push_back(obj);
            } else {
                unbounded_objects.push_back(obj);
            }
        }
        
        objects = bounded_objects;
        
        // Build BVH
        if (!bounded_objects.empty()) {
            root = build_recursive(bounded_objects, 0, bounded_objects.size(), 0);
        }
        
        std::cout << "PacketBVH built: " << bounded_objects.size() << " bounded objects, "
                  << unbounded_objects.size() << " unbounded objects" << std::endl;
        std::cout << "PacketBVH stats: " << node_count << " nodes, "
                  << leaf_count << " leaves, max depth " << max_depth << std::endl;
    }
    
    /**
     * @brief Test a ray packet against the BVH
     * 
     * Uses packet traversal for better SIMD utilization.
     * Falls back to single-ray traversal when packet coherence is lost.
     * 
     * @param packet Ray packet to test
     * @param t_min Minimum t values per ray
     * @param t_max Maximum t values per ray (updated on hit)
     * @param records Hit records (updated on hit)
     * @return Bitmask of which rays hit something
     */
    uint32_t hit_packet(
        const RayPacket& packet,
        const float* t_min,
        float* t_max,
        PacketHitRecords& records) const
    {
        if (!root) return 0;
        
        uint32_t hit_mask = 0;
        
        // Traverse BVH with packet
        hit_mask = traverse_packet(root.get(), packet, t_min, t_max, records);
        
        // Also test unbounded objects (single ray fallback)
        for (const auto& obj : unbounded_objects) {
            for (int i = 0; i < PACKET_SIZE; ++i) {
                if (!packet.active_mask[i]) continue;
                
                HitRecord hr;
                glm::vec3 origin = packet.get_origin(i);
                glm::vec3 direction = packet.get_direction(i);
                Ray ray(origin, direction);
                
                if (obj->hit(ray, t_min[i], t_max[i], hr)) {
                    t_max[i] = hr.t;
                    records.set_record(i, hr.t, hr.point, hr.normal, 
                                      hr.front_face, -1);  // -1 = use object's material
                    hit_mask |= (1u << i);
                }
            }
        }
        
        return hit_mask;
    }
    
    /**
     * @brief Single ray hit test (for compatibility)
     */
    bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const {
        if (!root) return false;
        
        bool hit_anything = false;
        float closest = t_max;
        
        // Test BVH
        hit_anything = traverse_single(root.get(), ray, t_min, closest, record);
        
        // Test unbounded objects
        HitRecord temp_record;
        for (const auto& obj : unbounded_objects) {
            if (obj->hit(ray, t_min, closest, temp_record)) {
                hit_anything = true;
                closest = temp_record.t;
                record = temp_record;
            }
        }
        
        return hit_anything;
    }
    
    /**
     * @brief Get bounding box of the entire scene
     */
    bool bounding_box(AABB& output_box) const {
        if (root) {
            output_box = root->aabb;
            return true;
        }
        return false;
    }
    
    /**
     * @brief Get statistics about the BVH
     */
    void get_stats(int& nodes, int& leaves, int& depth) const {
        nodes = node_count;
        leaves = leaf_count;
        depth = max_depth;
    }
    
private:
    /**
     * @brief Recursively build the BVH
     */
    std::shared_ptr<PacketBVHNode> build_recursive(
        std::vector<std::shared_ptr<Hittable>>& objs,
        size_t start, size_t end, int depth)
    {
        auto node = std::make_shared<PacketBVHNode>();
        node_count++;
        max_depth = std::max(max_depth, depth);
        
        size_t span = end - start;
        
        if (span == 0) {
            return nullptr;
        }
        
        if (span == 1) {
            // Leaf node
            leaf_count++;
            node->object = objs[start];
            node->object_index = static_cast<int>(start);
            objs[start]->bounding_box(node->aabb);
            node->bounds = SIMDAABBBounds(node->aabb.min_point, node->aabb.max_point);
            
            // Try to extract primitive data for packet intersection
            // Note: In a real implementation, you'd use dynamic_cast or type IDs
            // to identify and extract primitive-specific data
            
            return node;
        }
        
        if (span == 2) {
            // Two objects - make children
            AABB box_left, box_right;
            objs[start]->bounding_box(box_left);
            objs[start + 1]->bounding_box(box_right);
            
            node->left = build_recursive(objs, start, start + 1, depth + 1);
            node->right = build_recursive(objs, start + 1, end, depth + 1);
            
            node->aabb = surrounding_box(box_left, box_right);
            node->bounds = SIMDAABBBounds(node->aabb.min_point, node->aabb.max_point);
            
            return node;
        }
        
        // Multiple objects - compute combined bounding box to choose split axis
        AABB combined_box;
        for (size_t i = start; i < end; ++i) {
            AABB obj_box;
            if (objs[i]->bounding_box(obj_box)) {
                combined_box.expand(obj_box);
            }
        }
        
        int axis = combined_box.longest_axis();
        
        // Sort by centroid along chosen axis
        auto comparator = [axis](const std::shared_ptr<Hittable>& a,
                                  const std::shared_ptr<Hittable>& b) {
            AABB box_a, box_b;
            a->bounding_box(box_a);
            b->bounding_box(box_b);
            return box_a.center()[axis] < box_b.center()[axis];
        };
        
        std::sort(objs.begin() + start, objs.begin() + end, comparator);
        
        size_t mid = start + span / 2;
        
        node->left = build_recursive(objs, start, mid, depth + 1);
        node->right = build_recursive(objs, mid, end, depth + 1);
        
        // Compute combined AABB
        AABB box_left, box_right;
        if (node->left) node->left->aabb.is_valid() ? box_left = node->left->aabb : AABB();
        if (node->right) node->right->aabb.is_valid() ? box_right = node->right->aabb : AABB();
        
        if (node->left && node->right) {
            node->aabb = surrounding_box(node->left->aabb, node->right->aabb);
        } else if (node->left) {
            node->aabb = node->left->aabb;
        } else if (node->right) {
            node->aabb = node->right->aabb;
        }
        
        node->bounds = SIMDAABBBounds(node->aabb.min_point, node->aabb.max_point);
        
        return node;
    }
    
    /**
     * @brief Traverse BVH with a ray packet
     */
    uint32_t traverse_packet(
        const PacketBVHNode* node,
        const RayPacket& packet,
        const float* t_min,
        float* t_max,
        PacketHitRecords& records) const
    {
        if (!node) return 0;
        
        // Test packet against node's AABB
        uint32_t box_hit_mask = intersect_aabb_packet(packet, node->bounds, t_min, t_max);
        
        if (box_hit_mask == 0) {
            return 0;  // No rays hit the bounding box
        }
        
        if (node->is_leaf()) {
            // Leaf node - test against the actual object
            // For now, fall back to single ray testing
            uint32_t hit_mask = 0;
            
            for (int i = 0; i < PACKET_SIZE; ++i) {
                if (!(box_hit_mask & (1u << i))) continue;
                if (!packet.active_mask[i]) continue;
                
                HitRecord hr;
                glm::vec3 origin = packet.get_origin(i);
                glm::vec3 direction = packet.get_direction(i);
                Ray ray(origin, direction);
                
                if (node->object->hit(ray, t_min[i], t_max[i], hr)) {
                    t_max[i] = hr.t;
                    records.set_record(i, hr.t, hr.point, hr.normal,
                                      hr.front_face, node->object_index);
                    hit_mask |= (1u << i);
                }
            }
            
            return hit_mask;
        }
        
        // Internal node - recurse into children
        uint32_t hit_mask = 0;
        
        // Test left child
        if (node->left) {
            hit_mask |= traverse_packet(node->left.get(), packet, t_min, t_max, records);
        }
        
        // Test right child (with potentially updated t_max from left hits)
        if (node->right) {
            hit_mask |= traverse_packet(node->right.get(), packet, t_min, t_max, records);
        }
        
        return hit_mask;
    }
    
    /**
     * @brief Traverse BVH with a single ray
     */
    bool traverse_single(
        const PacketBVHNode* node,
        const Ray& ray,
        float t_min,
        float& t_max,
        HitRecord& record) const
    {
        if (!node) return false;
        
        // Test ray against AABB
        if (!node->aabb.hit(ray, t_min, t_max)) {
            return false;
        }
        
        if (node->is_leaf()) {
            return node->object->hit(ray, t_min, t_max, record);
        }
        
        // Internal node - recurse
        bool hit_left = node->left && traverse_single(node->left.get(), ray, t_min, t_max, record);
        
        // Update t_max if we hit left
        float new_t_max = hit_left ? record.t : t_max;
        
        bool hit_right = node->right && traverse_single(node->right.get(), ray, t_min, new_t_max, record);
        
        return hit_left || hit_right;
    }
};

// ============================================================================
// Packet Scene - Wraps PacketBVH for use in rendering
// ============================================================================

/**
 * @brief Scene wrapper that supports both packet and single-ray traversal
 */
class PacketScene : public Hittable {
private:
    PacketBVH bvh;
    std::vector<std::shared_ptr<Material>> materials;
    
public:
    PacketScene() = default;
    
    PacketScene(const std::vector<std::shared_ptr<Hittable>>& objects)
        : bvh(objects) {}
    
    /**
     * @brief Single ray hit test (Hittable interface)
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        return bvh.hit(ray, t_min, t_max, record);
    }
    
    /**
     * @brief Get bounding box (Hittable interface)
     */
    virtual bool bounding_box(AABB& output_box) const override {
        return bvh.bounding_box(output_box);
    }
    
    /**
     * @brief Packet ray hit test
     */
    uint32_t hit_packet(
        const RayPacket& packet,
        const float* t_min,
        float* t_max,
        PacketHitRecords& records) const
    {
        return bvh.hit_packet(packet, t_min, t_max, records);
    }
    
    /**
     * @brief Get BVH statistics
     */
    void get_stats(int& nodes, int& leaves, int& depth) const {
        bvh.get_stats(nodes, leaves, depth);
    }
};

} // namespace simd
