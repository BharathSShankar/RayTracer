#pragma once

#include <glm/glm.hpp>
#include "Ray.h"
#include "Hittable.h"

struct HitRecord;  // Forward declaration

/**
 * @brief Abstract base class for materials
 * Defines how light interacts with surfaces
 */
class Material {
public:
    virtual ~Material() = default;
    
    /**
     * @brief Calculate scattered ray and attenuation
     * @param ray_in Incoming ray
     * @param record Hit information
     * @param attenuation Output color filter
     * @param scattered Output scattered ray
     * @return true if scattered, false if absorbed
     * 
     * Phase 3: Implement scatter() for Lambertian, Metal, and Dielectric
     */
    virtual bool scatter(const Ray& ray_in, const HitRecord& record, 
                        glm::vec3& attenuation, Ray& scattered) const = 0;
};

/**
 * @brief Lambertian (diffuse) material
 * Phase 3: Implement random hemisphere scattering
 */
class Lambertian : public Material {
private:
    glm::vec3 albedo;
    
public:
    Lambertian(const glm::vec3& albedo) : albedo(albedo) {}
    
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        // Phase 3: Implement diffuse scattering
        (void)ray_in;
        (void)record;
        (void)attenuation;
        (void)scattered;
        return false;
    }
};

/**
 * @brief Metal (reflective) material
 * Phase 3: Implement mirror reflection with optional fuzz
 */
class Metal : public Material {
private:
    glm::vec3 albedo;
    float fuzz;
    
public:
    Metal(const glm::vec3& albedo, float fuzz) : albedo(albedo), fuzz(fuzz < 1.0f ? fuzz : 1.0f) {}
    
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        // Phase 3: Implement metal reflection
        (void)ray_in;
        (void)record;
        (void)attenuation;
        (void)scattered;
        return false;
    }
};

/**
 * @brief Dielectric (glass) material
 * Phase 3: Implement refraction using Snell's law [ADVANCED]
 */
class Dielectric : public Material {
private:
    float index_of_refraction;
    
public:
    Dielectric(float index_of_refraction) : index_of_refraction(index_of_refraction) {}
    
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        // Phase 3: Implement dielectric refraction/reflection
        (void)ray_in;
        (void)record;
        (void)attenuation;
        (void)scattered;
        return false;
    }
};
