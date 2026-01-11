#include <glm/glm.hpp>
#include <iostream>
#include <cassert>
#include <cmath>

#include "../src/Ray.h"
#include "../src/Sphere.h"

// Simple test framework
int tests_passed = 0;
int tests_failed = 0;

#define TEST(name) void name()
#define ASSERT_TRUE(condition) \
    if (condition) { \
        tests_passed++; \
    } else { \
        tests_failed++; \
        std::cerr << "FAILED: " << __FUNCTION__ << " at line " << __LINE__ << std::endl; \
    }

#define ASSERT_FALSE(condition) ASSERT_TRUE(!(condition))

#define ASSERT_NEAR(a, b, epsilon) \
    ASSERT_TRUE(std::abs((a) - (b)) < (epsilon))

#define ASSERT_VEC3_NEAR(v1, v2, epsilon) \
    do { \
        ASSERT_NEAR((v1).x, (v2).x, epsilon); \
        ASSERT_NEAR((v1).y, (v2).y, epsilon); \
        ASSERT_NEAR((v1).z, (v2).z, epsilon); \
    } while(0)

// ========== RAY TESTS ==========

TEST(test_ray_at) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    
    glm::vec3 p0 = ray.at(0.0f);
    ASSERT_VEC3_NEAR(p0, glm::vec3(0.0f, 0.0f, 0.0f), 0.0001f);
    
    glm::vec3 p1 = ray.at(1.0f);
    ASSERT_VEC3_NEAR(p1, glm::vec3(1.0f, 0.0f, 0.0f), 0.0001f);
    
    glm::vec3 p2 = ray.at(2.5f);
    ASSERT_VEC3_NEAR(p2, glm::vec3(2.5f, 0.0f, 0.0f), 0.0001f);
}

TEST(test_ray_at_negative_t) {
    Ray ray(glm::vec3(1.0f, 2.0f, 3.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    
    glm::vec3 p = ray.at(-1.0f);
    ASSERT_VEC3_NEAR(p, glm::vec3(1.0f, 1.0f, 3.0f), 0.0001f);
}

// ========== SPHERE TESTS ==========

TEST(test_sphere_normal) {
    Sphere sphere(glm::vec3(0.0f, 0.0f, 0.0f), 1.0f);
    
    // Point on top of sphere
    glm::vec3 n1 = sphere.normal_at(glm::vec3(0.0f, 1.0f, 0.0f));
    ASSERT_VEC3_NEAR(n1, glm::vec3(0.0f, 1.0f, 0.0f), 0.0001f);
    
    // Point on right side
    glm::vec3 n2 = sphere.normal_at(glm::vec3(1.0f, 0.0f, 0.0f));
    ASSERT_VEC3_NEAR(n2, glm::vec3(1.0f, 0.0f, 0.0f), 0.0001f);
    
    // Point at 45 degrees
    float inv_sqrt2 = 1.0f / std::sqrt(2.0f);
    glm::vec3 n3 = sphere.normal_at(glm::vec3(inv_sqrt2, inv_sqrt2, 0.0f));
    ASSERT_VEC3_NEAR(n3, glm::vec3(inv_sqrt2, inv_sqrt2, 0.0f), 0.0001f);
}

TEST(test_sphere_normal_offset_sphere) {
    Sphere sphere(glm::vec3(1.0f, 2.0f, 3.0f), 1.0f);
    
    glm::vec3 n = sphere.normal_at(glm::vec3(1.0f, 3.0f, 3.0f));
    ASSERT_VEC3_NEAR(n, glm::vec3(0.0f, 1.0f, 0.0f), 0.0001f);
}

TEST(test_ray_sphere_intersection_hit) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    ASSERT_TRUE(hit);
    ASSERT_NEAR(t, 4.0f, 0.0001f);
}

TEST(test_ray_sphere_intersection_miss) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(5.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    ASSERT_FALSE(hit);
}

TEST(test_ray_sphere_intersection_behind) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    ASSERT_FALSE(hit);
}

TEST(test_ray_sphere_intersection_inside) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, 0.0f), 2.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    ASSERT_TRUE(hit);
    ASSERT_NEAR(t, 2.0f, 0.0001f);  // Should hit at exit point
}

TEST(test_ray_sphere_tangent) {
    Ray ray(glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    ASSERT_TRUE(hit);
    ASSERT_NEAR(t, 5.0f, 0.0001f);
}

TEST(test_ray_sphere_t_min_t_max) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    
    // t is at 4.0, should be within range [0.001, 10.0]
    bool hit1 = sphere.intersect(ray, 0.001f, 10.0f, t);
    ASSERT_TRUE(hit1);
    
    // t is at 4.0, should be outside range [0.001, 3.0]
    bool hit2 = sphere.intersect(ray, 0.001f, 3.0f, t);
    ASSERT_FALSE(hit2);
}

// ========== INTEGRATION TEST ==========

TEST(test_integration_ray_at_intersection) {
    // Create ray and sphere
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    // Find intersection
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    ASSERT_TRUE(hit);
    
    // Calculate hit point
    glm::vec3 hit_point = ray.at(t);
    ASSERT_VEC3_NEAR(hit_point, glm::vec3(0.0f, 0.0f, -4.0f), 0.0001f);
    
    // Calculate normal
    glm::vec3 normal = sphere.normal_at(hit_point);
    ASSERT_VEC3_NEAR(normal, glm::vec3(0.0f, 0.0f, 1.0f), 0.0001f);
}

// ========== MAIN TEST RUNNER ==========

int main() {
    std::cout << "Running Ray Tracer Tests..." << std::endl;
    std::cout << "================================" << std::endl;
    
    // Run all tests
    test_ray_at();
    test_ray_at_negative_t();
    test_sphere_normal();
    test_sphere_normal_offset_sphere();
    test_ray_sphere_intersection_hit();
    test_ray_sphere_intersection_miss();
    test_ray_sphere_intersection_behind();
    test_ray_sphere_intersection_inside();
    test_ray_sphere_tangent();
    test_ray_sphere_t_min_t_max();
    test_integration_ray_at_intersection();
    
    // Print results
    std::cout << "================================" << std::endl;
    std::cout << "Tests Passed: " << tests_passed << std::endl;
    std::cout << "Tests Failed: " << tests_failed << std::endl;
    
    if (tests_failed == 0) {
        std::cout << "\n✓ All tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "\n✗ Some tests failed!" << std::endl;
        return 1;
    }
}
