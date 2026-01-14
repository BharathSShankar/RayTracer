#pragma once

#include "Hittable.h"
#include "AABB.h"
#include <vector>
#include <memory>
#include <algorithm>
#include <iostream>

/**
 * @brief Bounding Volume Hierarchy node for spatial acceleration
 * 
 * BVH is a tree structure that recursively divides scene objects
 * into groups based on their spatial location. This allows for
 * O(log n) ray-object intersection tests instead of O(n).
 * 
 * Each node contains:
 * - A bounding box that encloses all children
 * - Either two child nodes (internal node) or a single object (leaf node)
 */
class BVHNode : public Hittable {
private:
    std::shared_ptr<Hittable> left;   // Left child (or the object for leaf nodes)
    std::shared_ptr<Hittable> right;  // Right child (nullptr for leaf nodes)
    AABB box;                          // Bounding box for this node

public:
    BVHNode() {}

    /**
     * @brief Construct a BVH from a list of objects
     * @param objects List of hittable objects
     * @param start Start index in the list
     * @param end End index in the list (exclusive)
     * 
     * Recursively builds the BVH tree by:
     * 1. Choosing a random axis to split on
     * 2. Sorting objects along that axis
     * 3. Recursively building left and right subtrees
     */
    BVHNode(const std::vector<std::shared_ptr<Hittable>>& src_objects,
            size_t start, size_t end) {
        
        // Make a modifiable copy of the objects
        auto objects = src_objects;
        
        size_t object_span = end - start;
        
        if (object_span == 0) {
            // Empty - shouldn't happen, but handle gracefully
            left = nullptr;
            right = nullptr;
            return;
        }
        
        if (object_span == 1) {
            // Leaf node - single object
            left = objects[start];
            right = nullptr;
            left->bounding_box(box);
        } else if (object_span == 2) {
            // Two objects - make them both children
            AABB box_left, box_right;
            objects[start]->bounding_box(box_left);
            objects[start + 1]->bounding_box(box_right);
            
            left = objects[start];
            right = objects[start + 1];
            box = surrounding_box(box_left, box_right);
        } else {
            // Multiple objects - split and recurse
            // Choose axis based on longest extent of bounding box
            AABB temp_box;
            for (size_t i = start; i < end; i++) {
                AABB obj_box;
                if (objects[i]->bounding_box(obj_box)) {
                    temp_box.expand(obj_box);
                }
            }
            int axis = temp_box.longest_axis();
            
            // Sort objects by their centroid along the chosen axis
            auto comparator = [axis](const std::shared_ptr<Hittable>& a,
                                     const std::shared_ptr<Hittable>& b) {
                AABB box_a, box_b;
                a->bounding_box(box_a);
                b->bounding_box(box_b);
                return box_a.center()[axis] < box_b.center()[axis];
            };
            
            std::sort(objects.begin() + start, objects.begin() + end, comparator);
            
            // Split at midpoint
            size_t mid = start + object_span / 2;
            
            // Recursively build subtrees
            left = std::make_shared<BVHNode>(objects, start, mid);
            right = std::make_shared<BVHNode>(objects, mid, end);
            
            // Compute bounding box
            AABB box_left, box_right;
            left->bounding_box(box_left);
            right->bounding_box(box_right);
            box = surrounding_box(box_left, box_right);
        }
    }

    /**
     * @brief Construct a BVH from a vector of objects
     */
    BVHNode(const std::vector<std::shared_ptr<Hittable>>& objects)
        : BVHNode(objects, 0, objects.size()) {}

    /**
     * @brief Test ray intersection with this BVH node
     * 
     * First tests against the bounding box for early rejection.
     * If hit, recurses into children to find actual object intersections.
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        // First, test against bounding box for early rejection
        if (!box.hit(ray, t_min, t_max)) {
            return false;
        }
        
        // Test against children
        bool hit_left = left && left->hit(ray, t_min, t_max, record);
        
        // If we hit left, narrow the search range for right
        bool hit_right = right && right->hit(ray, t_min, 
                                              hit_left ? record.t : t_max, 
                                              record);
        
        return hit_left || hit_right;
    }

    /**
     * @brief Get the bounding box for this node
     */
    virtual bool bounding_box(AABB& output_box) const override {
        output_box = box;
        return true;
    }
    
    /**
     * @brief Get statistics about this BVH
     */
    void get_stats(int& node_count, int& leaf_count, int& max_depth, int depth = 0) const {
        node_count++;
        
        if (!right) {
            // Leaf node
            leaf_count++;
            max_depth = std::max(max_depth, depth);
        } else {
            // Internal node - recurse
            if (auto left_bvh = std::dynamic_pointer_cast<BVHNode>(left)) {
                left_bvh->get_stats(node_count, leaf_count, max_depth, depth + 1);
            } else {
                leaf_count++;
                max_depth = std::max(max_depth, depth + 1);
            }
            
            if (auto right_bvh = std::dynamic_pointer_cast<BVHNode>(right)) {
                right_bvh->get_stats(node_count, leaf_count, max_depth, depth + 1);
            } else {
                leaf_count++;
                max_depth = std::max(max_depth, depth + 1);
            }
        }
    }
};

/**
 * @brief Build a BVH from a scene, keeping unbounded objects separate
 * 
 * This is useful because some objects (like infinite planes) cannot
 * be placed in a BVH. This function separates bounded and unbounded
 * objects and returns a composite hittable that handles both.
 */
class BVHScene : public Hittable {
private:
    std::shared_ptr<BVHNode> bvh;                              // BVH for bounded objects
    std::vector<std::shared_ptr<Hittable>> unbounded_objects;  // Objects without bounds
    AABB total_box;

public:
    BVHScene() {}
    
    /**
     * @brief Build from a list of objects
     */
    BVHScene(const std::vector<std::shared_ptr<Hittable>>& objects) {
        std::vector<std::shared_ptr<Hittable>> bounded_objects;
        
        // Separate bounded and unbounded objects
        for (const auto& obj : objects) {
            AABB temp_box;
            if (obj->bounding_box(temp_box)) {
                bounded_objects.push_back(obj);
            } else {
                unbounded_objects.push_back(obj);
            }
        }
        
        // Build BVH for bounded objects
        if (!bounded_objects.empty()) {
            bvh = std::make_shared<BVHNode>(bounded_objects);
            bvh->bounding_box(total_box);
        }
        
        std::cout << "BVH built: " << bounded_objects.size() << " bounded objects, "
                  << unbounded_objects.size() << " unbounded objects" << std::endl;
        
        // Print BVH stats
        if (bvh) {
            int node_count = 0, leaf_count = 0, max_depth = 0;
            bvh->get_stats(node_count, leaf_count, max_depth);
            std::cout << "BVH stats: " << node_count << " nodes, "
                      << leaf_count << " leaves, max depth " << max_depth << std::endl;
        }
    }

    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        bool hit_anything = false;
        float closest_so_far = t_max;
        HitRecord temp_record;
        
        // Test against BVH (bounded objects)
        if (bvh && bvh->hit(ray, t_min, closest_so_far, temp_record)) {
            hit_anything = true;
            closest_so_far = temp_record.t;
            record = temp_record;
        }
        
        // Test against unbounded objects (like infinite planes)
        for (const auto& obj : unbounded_objects) {
            if (obj->hit(ray, t_min, closest_so_far, temp_record)) {
                hit_anything = true;
                closest_so_far = temp_record.t;
                record = temp_record;
            }
        }
        
        return hit_anything;
    }

    virtual bool bounding_box(AABB& output_box) const override {
        if (bvh) {
            output_box = total_box;
            return true;
        }
        return false;
    }
    
    size_t bounded_count() const {
        return bvh ? 1 : 0;  // BVH is a single hittable
    }
    
    size_t unbounded_count() const {
        return unbounded_objects.size();
    }
};
