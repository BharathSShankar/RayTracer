#pragma once

#include <glm/glm.hpp>
#include "Ray.h"
#include "Hittable.h"

// Forward declaration to avoid circular dependency
struct HitRecord;

/**
 * @brief Abstract base class for materials
 * 
 * Materials define how light interacts with surfaces:
 * - What color/intensity of light is scattered?
 * - In what direction is light scattered?
 * - Is light absorbed or reflected?
 * 
 * LEARNING OBJECTIVES:
 * - Understand material properties in rendering
 * - Learn about different scattering models (Lambertian, Metal, Dielectric)
 * - Practice implementing pure virtual functions
 * - Understand the relationship between materials and lighting
 */
class Material {
public:
    /**
     * @brief Virtual destructor for proper cleanup
     */
    virtual ~Material() = default;
    
    /**
     * @brief Calculate how a ray scatters when hitting this material
     * @param ray_in The incoming ray that hit the surface
     * @param record Information about the hit (point, normal, etc.)
     * @param attenuation Output - how much light is absorbed (color filter)
     * @param scattered Output - the scattered ray direction
     * @return true if ray is scattered, false if absorbed
     * 
     * TODO: This will be implemented by derived material classes
     * 
     * CONCEPT:
     * When light hits a surface, it can:
     * - Be absorbed (return false)
     * - Scatter in a new direction (return true, set scattered ray)
     * - Be attenuated/colored (multiply by surface color)
     * 
     * Different materials scatter differently:
     * - Diffuse (Lambertian): Scatters randomly in hemisphere around normal
     * - Metal: Reflects in mirror direction (may be fuzzy)
     * - Glass (Dielectric): Refracts or reflects based on angle
     */
    virtual bool scatter(const Ray& ray_in, const HitRecord& record, 
                        glm::vec3& attenuation, Ray& scattered) const = 0;
};

/**
 * @brief Lambertian (diffuse) material - matte surfaces
 * 
 * Examples: paper, unpolished wood, concrete, fabric
 * 
 * TASK: Implement this material class
 * 
 * BEHAVIOR:
 * Lambertian surfaces scatter light randomly in all directions in the
 * hemisphere around the surface normal. This creates a matte appearance.
 * 
 * TODO - IMPLEMENT:
 * 1. Add a color (albedo) member variable
 * 2. Implement constructor to set the color
 * 3. Implement scatter() function:
 *    - Generate a random direction in the hemisphere around the normal
 *    - Create a scattered ray from hit point in that direction
 *    - Set attenuation to the material's color
 *    - Return true (Lambertian always scatters)
 * 
 * HINTS FOR scatter():
 * - Scattered ray origin: record.point (the hit point)
 * - Scattered ray direction: record.normal + random_unit_vector()
 * - Attenuation: this->albedo (the material's color)
 * - Return: true
 * 
 * CHALLENGES:
 * You'll need to implement random_unit_vector() - a helper function that
 * returns a random point on a unit sphere. Research rejection sampling!
 */
class Lambertian : public Material {
private:
    glm::vec3 albedo;  // Surface color
    
public:
    Lambertian(const glm::vec3& albedo) : albedo(albedo) {}
    
    /**
     * @brief Scatter implementation - YOU NEED TO IMPLEMENT THIS!
     *
     * TODO: Implement Lambertian scattering
     * - Generate random direction in hemisphere around normal
     * - Set scattered ray
     * - Set attenuation to albedo
     * - Return true
     */
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        // STUB IMPLEMENTATION - Replace with actual Lambertian scattering!
        (void)ray_in;  // Suppress unused parameter warning
        (void)record;
        (void)attenuation;
        (void)scattered;
        return false;  // Change to true when you implement this
    }
};

/**
 * @brief Metal (reflective) material - shiny surfaces
 * 
 * Examples: polished metal, mirrors, chrome
 * 
 * TASK: Implement this material class
 * 
 * BEHAVIOR:
 * Metal reflects light in a mirror-like fashion. The reflection direction
 * is determined by the law of reflection: angle of incidence = angle of reflection.
 * 
 * TODO - IMPLEMENT:
 * 1. Add albedo (color) member variable
 * 2. Add fuzz factor (0 = perfect mirror, 1 = very fuzzy)
 * 3. Implement constructor
 * 4. Implement scatter() function:
 *    - Calculate reflected direction using reflect()
 *    - Add random fuzz to the reflection
 *    - Create scattered ray
 *    - Set attenuation to material color
 *    - Return false if reflection goes into surface
 * 
 * REFLECTION FORMULA:
 * reflected = v - 2 * dot(v, n) * n
 * Where v is incident direction, n is surface normal
 * 
 * HINTS:
 * - Use glm::reflect(incident, normal) or implement yourself
 * - Fuzzy reflections: add random_in_unit_sphere() * fuzz to reflection
 * - Check: dot(scattered.direction, record.normal) > 0
 *   (scattered ray should be above surface)
 * 
 * CHALLENGES:
 * Implement the reflect() function based on the formula above.
 * Understand why we check if scattered ray is above the surface.
 */
class Metal : public Material {
private:
    glm::vec3 albedo;
    float fuzz;
    
public:
    Metal(const glm::vec3& albedo, float fuzz) : albedo(albedo), fuzz(fuzz < 1.0f ? fuzz : 1.0f) {}
    
    /**
     * @brief Scatter implementation - YOU NEED TO IMPLEMENT THIS!
     *
     * TODO: Implement Metal reflection
     * - Calculate reflected direction
     * - Add fuzz
     * - Set scattered ray
     * - Set attenuation to albedo
     * - Return true if scattered ray is above surface
     */
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        // STUB IMPLEMENTATION - Replace with actual Metal reflection!
        (void)ray_in;
        (void)record;
        (void)attenuation;
        (void)scattered;
        return false;  // Change when you implement this
    }
};

/**
 * @brief Dielectric (glass) material - transparent/refractive surfaces
 * 
 * Examples: glass, water, diamond, crystal
 * 
 * TASK: Implement this material class (ADVANCED!)
 * 
 * BEHAVIOR:
 * Dielectric materials refract light. When light passes from one medium to
 * another (e.g., air to glass), it bends according to Snell's Law.
 * 
 * TODO - IMPLEMENT:
 * 1. Add index_of_refraction member (e.g., 1.5 for glass)
 * 2. Implement constructor
 * 3. Implement scatter() function:
 *    - Determine if ray is entering or exiting the material
 *    - Calculate refraction ratio
 *    - Use Snell's law to calculate refracted direction
 *    - Handle total internal reflection (Schlick approximation)
 *    - Randomly choose between reflection and refraction
 * 
 * SNELL'S LAW:
 * sin(θ') / sin(θ) = η / η'
 * Where η is refractive index of first medium, η' is second medium
 * 
 * SNELL'S LAW IN VECTOR FORM:
 * R' = (η/η') * (R + (-R·N)N) - N * sqrt(1 - (η/η')² * (1 - (-R·N)²))
 * 
 * TOTAL INTERNAL REFLECTION:
 * Occurs when (η/η')² * (1 - cos²θ) > 1
 * 
 * SCHLICK APPROXIMATION (for realistic glass):
 * R(θ) = R₀ + (1 - R₀)(1 - cos(θ))⁵
 * Where R₀ = ((n₁ - n₂) / (n₁ + n₂))²
 * 
 * HINTS:
 * - Use glm::refract() or implement Snell's law yourself
 * - Glass always has attenuation of (1, 1, 1) - doesn't absorb light
 * - Research Fresnel equations and Schlick approximation
 * - front_face determines if entering (air->glass) or exiting (glass->air)
 * 
 * CHALLENGES:
 * This is the most complex material! You'll need to:
 * 1. Implement refract() function using Snell's law
 * 2. Implement reflectance() using Schlick approximation
 * 3. Handle the entering vs exiting case properly
 * 4. Understand total internal reflection
 */
class Dielectric : public Material {
private:
    float index_of_refraction;
    
public:
    Dielectric(float index_of_refraction) : index_of_refraction(index_of_refraction) {}
    
    /**
     * @brief Scatter implementation - YOU NEED TO IMPLEMENT THIS! (ADVANCED)
     *
     * TODO: Implement Dielectric refraction/reflection
     * - Calculate refraction ratio based on front_face
     * - Use Snell's law for refraction
     * - Handle total internal reflection
     * - Use Schlick approximation for realistic glass
     * - Set scattered ray
     * - Set attenuation to (1, 1, 1) - glass doesn't absorb
     * - Return true
     */
    virtual bool scatter(const Ray& ray_in, const HitRecord& record,
                        glm::vec3& attenuation, Ray& scattered) const override {
        // STUB IMPLEMENTATION - Replace with actual Dielectric refraction!
        (void)ray_in;
        (void)record;
        (void)attenuation;
        (void)scattered;
        return false;  // Change when you implement this
    }
    
    // HELPER FUNCTION - Schlick approximation for reflectance
    // TODO: Implement this helper function
    // static float reflectance(float cosine, float ref_idx) {
    //     float r0 = (1.0f - ref_idx) / (1.0f + ref_idx);
    //     r0 = r0 * r0;
    //     return r0 + (1.0f - r0) * pow((1.0f - cosine), 5.0f);
    // }
};

/**
 * ===================================================================================
 * MATERIAL SYSTEM DESIGN NOTES
 * ===================================================================================
 * 
 * WHY SEPARATE MATERIALS FROM GEOMETRY?
 * - Same geometry can have different materials (red sphere vs blue sphere)
 * - Same material can be applied to different geometries
 * - Follows Single Responsibility Principle (geometry ≠ appearance)
 * - Easier to extend with new material types
 * 
 * RENDERING EQUATION SIMPLIFIED:
 * For each ray hit:
 *   1. Find what it hits (geometry/Hittable)
 *   2. Ask material: "How does light scatter here?"
 *   3. Trace scattered ray recursively
 *   4. Accumulate colors with attenuation
 * 
 * PHYSICALLY-BASED RENDERING (PBR):
 * These material models approximate real physics:
 * - Lambertian: Conservation of energy, random scattering
 * - Metal: Perfect reflection, energy loss through absorption
 * - Dielectric: Snell's law, Fresnel equations
 * 
 * FUTURE EXTENSIONS:
 * - Emissive materials (light sources)
 * - Subsurface scattering
 * - Anisotropic materials
 * - Texture mapping
 * - Normal mapping
 * 
 * ===================================================================================
 * LEARNING PATH AND RESOURCES
 * ===================================================================================
 * 
 * Start with Lambertian (easiest):
 * 1. Learn about random number generation in C++
 * 2. Implement random_unit_vector() using rejection sampling
 * 3. Understand hemisphere sampling
 * 
 * Then Metal:
 * 1. Study the law of reflection
 * 2. Understand the dot product in reflection formula
 * 3. Experiment with fuzz parameter
 * 
 * Finally Dielectric (hardest):
 * 1. Read about Snell's law and refraction
 * 2. Understand total internal reflection
 * 3. Study Fresnel equations and Schlick approximation
 * 4. Debug with index_of_refraction = 1.0 (no refraction)
 * 
 * Recommended reading:
 * - "Ray Tracing in One Weekend" by Peter Shirley
 * - "Physically Based Rendering" by Pharr, Jakob, Humphreys
 * - Research papers on BRDF (Bidirectional Reflectance Distribution Function)
 * 
 * ===================================================================================
 */
