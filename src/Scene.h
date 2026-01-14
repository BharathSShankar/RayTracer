#pragma once

#include "Hittable.h"
#include <vector>
#include <memory>

/**
 * @brief Scene container for managing all hittable objects
 * Implements composite pattern for recursive composition
 */
class Scene : public Hittable {
private:
    std::vector<std::shared_ptr<Hittable>> objects;
    
public:
    Scene() {}
    Scene(const std::vector<std::shared_ptr<Hittable>>& objects) : objects(objects) {}
    
    void add(std::shared_ptr<Hittable> object) {
        objects.push_back(object);
    }
    
    void clear() {
        objects.clear();
    }
    
    size_t size() const {
        return objects.size(); 
    }
    
    /**
     * @brief Find closest ray intersection with any object in scene
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        bool hit_anything = false;
        float closest_so_far = t_max;
        HitRecord temp_record;

        for (const auto& object: objects) {
            if (object->hit(ray, t_min, closest_so_far, temp_record)) {
                hit_anything = true;
                closest_so_far = temp_record.t;
                record = temp_record;
            }
        }

        return hit_anything;
    }
    
    /**
     * @brief Get the bounding box that contains all objects in the scene
     * @param output_box Output AABB
     * @return true if all bounded objects have valid bounding boxes
     *
     * Note: Objects without bounding boxes (like infinite planes) are skipped
     */
    virtual bool bounding_box(AABB& output_box) const override {
        if (objects.empty()) return false;
        
        AABB temp_box;
        bool first_box = true;
        
        for (const auto& object : objects) {
            if (!object->bounding_box(temp_box)) {
                // Skip objects without bounding boxes (like infinite planes)
                continue;
            }
            
            if (first_box) {
                output_box = temp_box;
                first_box = false;
            } else {
                output_box = surrounding_box(output_box, temp_box);
            }
        }
        
        return !first_box;  // Return true if we found at least one bounded object
    }
    
    /**
     * @brief Get the raw list of objects (useful for BVH construction)
     */
    const std::vector<std::shared_ptr<Hittable>>& get_objects() const {
        return objects;
    }
    
    std::shared_ptr<Hittable> operator[](size_t index) const {
        return objects[index];
    }
    
    auto begin() { return objects.begin(); }
    auto begin() const { return objects.begin(); }
    auto end() { return objects.end(); }
    auto end() const { return objects.end(); }
};
