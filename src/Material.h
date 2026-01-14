#pragma once

#include <glm/glm.hpp>
#include <random>
#include "Ray.h"
#include "Hittable.h"

struct HitRecord;

/**
 * @brief Abstract base class for materials
 * Defines how light interacts with surfaces
 */
class Material {
public:
    virtual ~Material() = default;
    
    /**
     * @brief Calculate scattered ray and attenuation when ray hits material
     * @param ray_in Incoming ray that hit the surface
     * @param record Hit information (point, normal, etc.)
     * @param attenuation Output - color filter applied to scattered light
     * @param scattered Output - the new scattered ray direction
     * @return true if ray is scattered, false if absorbed
     */
    virtual bool scatter(const Ray& ray_in, const HitRecord& record, 
                        glm::vec3& attenuation, Ray& scattered) const = 0;
};

// ========== HELPER FUNCTIONS ==========

float random_float() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dis(0.0f, 1.0f);
    return dis(gen);
}

glm::vec3 random_unit_vector() {
    glm::vec3 p;
    do {
        float a = random_float() * 2.0f - 1.0f;
        float b = random_float() * 2.0f - 1.0f;
        float c = random_float() * 2.0f - 1.0f;
        p = glm::vec3(a, b, c);
    } while (glm::length(p) >= 1.0f);
    return glm::normalize(p);
}

// ========== LAMBERTIAN (DIFFUSE) MATERIAL ==========

/**
 * @brief Lambertian (diffuse) material - creates matte surfaces
 * Examples: paper, unpolished wood, concrete, fabric, chalk
 */
class Lambertian : public Material {
private:
    glm::vec3 albedo;
    
public:
    Lambertian(const glm::vec3& albedo) : albedo(albedo) {}
    
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        glm::vec3 scatter_direction = record.normal + random_unit_vector();
        
        if (fabs(scatter_direction.x) < 1e-8 &&
            fabs(scatter_direction.y) < 1e-8 &&
            fabs(scatter_direction.z) < 1e-8) {
            scatter_direction = record.normal;
        }
        
        scattered = Ray(record.point + record.normal * 0.001f, scatter_direction);
        attenuation = albedo;
        return true;
    }
};

// ========== METAL (REFLECTIVE) MATERIAL ==========

/**
 * @brief Metal (reflective) material - creates shiny, mirror-like surfaces
 * Examples: polished metal, mirrors, chrome, shiny plastic
 */
class Metal : public Material {
private:
    glm::vec3 albedo;
    float fuzz;
    
public:
    Metal(const glm::vec3& albedo, float fuzz) 
        : albedo(albedo), fuzz(fuzz < 1.0f ? fuzz : 1.0f) {}
    
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        glm::vec3 reflected = glm::reflect(glm::normalize(ray_in.direction), record.normal);
        scattered = Ray(record.point + record.normal * 0.001f, reflected + fuzz * random_unit_vector());
        attenuation = albedo;
        return (glm::dot(scattered.direction, record.normal) > 0);
    }
};

// ========== DIELECTRIC (GLASS) MATERIAL ==========

/**
 * @brief Dielectric (glass) material - transparent, refractive surfaces
 * Examples: glass, water, diamond, crystal, ice
 */
class Dielectric : public Material {
private:
    float index_of_refraction;
    
    static float reflectance(float cosine, float ref_idx) {
        // Schlick's approximation for Fresnel reflectance
        float r0 = (1.0f - ref_idx) / (1.0f + ref_idx);
        r0 = r0 * r0;
        return r0 + (1.0f - r0) * pow((1.0f - cosine), 5.0f);
    }
    
public:
    Dielectric(float index_of_refraction) : index_of_refraction(index_of_refraction) {}
    
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        float refraction_ratio = record.front_face ? (1.0f / index_of_refraction) 
                                                    : index_of_refraction;
        glm::vec3 unit_direction = glm::normalize(ray_in.direction);
        float cos_theta = fmin(glm::dot(-unit_direction, record.normal), 1.0f);
        float sin_theta = sqrt(1.0f - cos_theta * cos_theta);
        bool cannot_refract = refraction_ratio * sin_theta > 1.0f;
        glm::vec3 direction;

        if (cannot_refract || reflectance(cos_theta, refraction_ratio) > random_float()) {
            direction = glm::reflect(unit_direction, record.normal);
        } else {
            direction = glm::refract(unit_direction, record.normal, refraction_ratio);
        }

        scattered = Ray(record.point + glm::normalize(direction) * 0.001f, direction);
        attenuation = glm::vec3(1.0f, 1.0f, 1.0f);
        return true;
    }
};
