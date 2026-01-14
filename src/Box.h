#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>
#include <algorithm>

/**
 * @brief Axis-Aligned Bounding Box (AABB) primitive
 * Uses slab method for ray intersection testing
 */
class Box : public Hittable {
private:
    glm::vec3 min_corner;
    glm::vec3 max_corner;
    std::shared_ptr<Material> material;
    
public:
    Box(const glm::vec3& corner1, const glm::vec3& corner2, std::shared_ptr<Material> material) {
        min_corner = glm::min(corner1, corner2);
        max_corner = glm::max(corner1, corner2);
        this->material = material;
    }
    
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        float t_near_x, t_far_x;

        if (std::abs(ray.direction.x) < 1e-8) {
            if (ray.origin.x < min_corner.x || ray.origin.x > max_corner.x)
                return false;
            t_near_x = -std::numeric_limits<float>::infinity();
            t_far_x = std::numeric_limits<float>::infinity();
        } else {
            t_near_x = (min_corner.x - ray.origin.x) / ray.direction.x;
            t_far_x = (max_corner.x - ray.origin.x) / ray.direction.x;
            if (t_near_x > t_far_x) std::swap(t_near_x, t_far_x);
        }   

        float t_near_y, t_far_y;

        if (std::abs(ray.direction.y) < 1e-8) {
            if (ray.origin.y < min_corner.y || ray.origin.y > max_corner.y)
                return false;
            t_near_y = -std::numeric_limits<float>::infinity();
            t_far_y = std::numeric_limits<float>::infinity();
        } else {
            t_near_y = (min_corner.y - ray.origin.y) / ray.direction.y;
            t_far_y = (max_corner.y - ray.origin.y) / ray.direction.y;
            if (t_near_y > t_far_y) std::swap(t_near_y, t_far_y);
        }

        float t_near_z, t_far_z;

        if (std::abs(ray.direction.z) < 1e-8) {
            if (ray.origin.z < min_corner.z || ray.origin.z > max_corner.z)
                return false;
            t_near_z = -std::numeric_limits<float>::infinity();
            t_far_z = std::numeric_limits<float>::infinity();
        } else {
            t_near_z = (min_corner.z - ray.origin.z) / ray.direction.z;
            t_far_z = (max_corner.z - ray.origin.z) / ray.direction.z;
            if (t_near_z > t_far_z) std::swap(t_near_z, t_far_z);
        }

        float t_enter = std::max({t_near_x, t_near_y, t_near_z});
        float t_exit = std::min({t_far_x, t_far_y, t_far_z}); 

        if (t_enter > t_exit) return false;
        if (t_exit < t_min) return false;
        if (t_enter > t_max) return false;

        // Determine which face was hit for normal calculation
        if (t_enter == t_near_x) {
            record.set_face_normal(ray, glm::vec3(-1, 0, 0));
        } else if (t_enter == t_far_x) {
            record.set_face_normal(ray, glm::vec3(1, 0, 0));
        } else if (t_enter == t_near_y) {
            record.set_face_normal(ray, glm::vec3(0, -1, 0));
        } else if (t_enter == t_far_y) {
            record.set_face_normal(ray, glm::vec3(0, 1, 0));
        } else if (t_enter == t_near_z) {
            record.set_face_normal(ray, glm::vec3(0, 0, -1));
        } else if (t_enter == t_far_z) {
            record.set_face_normal(ray, glm::vec3(0, 0, 1));
        }
        
        record.t = t_enter;
        record.point = ray.at(t_enter);
        record.material = material;

        return true;
    }
    
    /**
     * @brief Get the bounding box for this box
     * For an axis-aligned box, the AABB is simply the box itself
     */
    virtual bool bounding_box(AABB& output_box) const override {
        output_box = AABB(min_corner, max_corner);
        return true;
    }
    
    glm::vec3 get_min() const { return min_corner; }
    glm::vec3 get_max() const { return max_corner; }
};
