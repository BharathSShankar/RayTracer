#pragma once

#include "Hittable.h"
#include "Material.h"
#include <memory>

/**
 * @brief Triangle primitive defined by three vertices
 * Uses Möller-Trumbore algorithm for ray intersection
 */
class Triangle : public Hittable {
private:
    glm::vec3 v0, v1, v2;
    glm::vec3 normal;
    std::shared_ptr<Material> material;
    
public:
    Triangle(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, 
             std::shared_ptr<Material> material) {
        this->v0 = v0;
        this->v1 = v1;
        this->v2 = v2;  
        this->material = material;

        glm::vec3 edge1 = v1 - v0;
        glm::vec3 edge2 = v2 - v0;
        normal = glm::normalize(glm::cross(edge1, edge2));
    }
    
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        glm::vec3 edge1 = v1 - v0;
        glm::vec3 edge2 = v2 - v0;
        
        glm::vec3 h = glm::cross(ray.direction, edge2);
        float a = glm::dot(edge1, h);

        if (std::abs(a) < 1e-8) {
            return false;  // Parallel
        }

        float f = 1.0f / a;
        glm::vec3 s = ray.origin - v0;
        float u = f * glm::dot(s, h);

        if (u < 0.0f || u > 1.0f) {
            return false;
        }

        glm::vec3 q = glm::cross(s, edge1);
        float v = f * glm::dot(ray.direction, q);

        if (v < 0.0f || u + v > 1.0f) {
            return false;
        }

        float t = f * glm::dot(edge2, q);
        
        if (t < t_min || t > t_max) {
            return false;
        }
        
        record.t = t;
        record.point = ray.at(t);
        record.set_face_normal(ray, normal);
        record.material = material;

        return true;
    }
    
    /**
     * @brief Get the bounding box for this triangle
     * The AABB is the min/max of all three vertices
     */
    virtual bool bounding_box(AABB& output_box) const override {
        glm::vec3 min_pt = glm::min(glm::min(v0, v1), v2);
        glm::vec3 max_pt = glm::max(glm::max(v0, v1), v2);
        
        // Pad thin boxes to avoid degenerate cases
        output_box = AABB(min_pt, max_pt).padded();
        return true;
    }
    
    glm::vec3 get_v0() const { return v0; }
    glm::vec3 get_v1() const { return v1; }
    glm::vec3 get_v2() const { return v2; }
    glm::vec3 get_normal() const { return normal; }
};
