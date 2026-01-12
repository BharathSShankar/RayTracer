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

        if (hit_anything) {
            return true;
        }

        return false;
    }
    
    std::shared_ptr<Hittable> operator[](size_t index) const {
        return objects[index];
    }
    
    auto begin() { return objects.begin(); }
    auto begin() const { return objects.begin(); }
    auto end() { return objects.end(); }
    auto end() const { return objects.end(); }
};
