#include <gtest/gtest.h>
#include <glm/glm.hpp>
#include <cmath>
#include <memory>

#include "../src/Ray.h"
#include "../src/Hittable.h"
#include "../src/Sphere.h"
#include "../src/Plane.h"
#include "../src/Triangle.h"
#include "../src/Box.h"
#include "../src/Scene.h"
#include "../src/Camera.h"
#include "../src/Material.h"

// Helper macro for comparing vec3 values with epsilon tolerance
#define ASSERT_VEC3_NEAR(v1, v2, epsilon) \
    do { \
        EXPECT_NEAR((v1).x, (v2).x, epsilon); \
        EXPECT_NEAR((v1).y, (v2).y, epsilon); \
        EXPECT_NEAR((v1).z, (v2).z, epsilon); \
    } while(0)

// ========== RAY TESTS ==========

TEST(RayTest, RayAt) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    
    glm::vec3 p0 = ray.at(0.0f);
    ASSERT_VEC3_NEAR(p0, glm::vec3(0.0f, 0.0f, 0.0f), 0.0001f);
    
    glm::vec3 p1 = ray.at(1.0f);
    ASSERT_VEC3_NEAR(p1, glm::vec3(1.0f, 0.0f, 0.0f), 0.0001f);
    
    glm::vec3 p2 = ray.at(2.5f);
    ASSERT_VEC3_NEAR(p2, glm::vec3(2.5f, 0.0f, 0.0f), 0.0001f);
}

TEST(RayTest, RayAtNegativeT) {
    Ray ray(glm::vec3(1.0f, 2.0f, 3.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    
    glm::vec3 p = ray.at(-1.0f);
    ASSERT_VEC3_NEAR(p, glm::vec3(1.0f, 1.0f, 3.0f), 0.0001f);
}

// ========== HIT RECORD TESTS ==========

TEST(HitRecordTest, SetFaceNormalFrontFace) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    glm::vec3 outward_normal(0.0f, 0.0f, 1.0f);  // Points toward ray origin
    
    HitRecord record;
    record.set_face_normal(ray, outward_normal);
    
    EXPECT_TRUE(record.front_face);
    ASSERT_VEC3_NEAR(record.normal, glm::vec3(0.0f, 0.0f, 1.0f), 0.0001f);
}

TEST(HitRecordTest, SetFaceNormalBackFace) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    glm::vec3 outward_normal(0.0f, 0.0f, 1.0f);  // Points same direction as ray
    
    HitRecord record;
    record.set_face_normal(ray, outward_normal);
    
    EXPECT_FALSE(record.front_face);
    ASSERT_VEC3_NEAR(record.normal, glm::vec3(0.0f, 0.0f, -1.0f), 0.0001f);
}

// ========== SPHERE TESTS (New Architecture) ==========

TEST(SphereTest, SphereHitBasic) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f, material);
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = sphere.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(record.t, 4.0f, 0.0001f);
    ASSERT_VEC3_NEAR(record.point, glm::vec3(0.0f, 0.0f, -4.0f), 0.0001f);
    ASSERT_VEC3_NEAR(record.normal, glm::vec3(0.0f, 0.0f, 1.0f), 0.0001f);
    EXPECT_TRUE(record.front_face);
}

TEST(SphereTest, SphereHitMiss) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    Sphere sphere(glm::vec3(5.0f, 0.0f, -5.0f), 1.0f, material);
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = sphere.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_FALSE(hit);
}

TEST(SphereTest, SphereHitTMinTMax) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f, material);
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    
    // Hit should be accepted (t = 4.0 is within [0.001, 10.0])
    bool hit1 = sphere.hit(ray, 0.001f, 10.0f, record);
    EXPECT_TRUE(hit1);
    
    // Hit should be rejected (t = 4.0 is outside [0.001, 3.0])
    bool hit2 = sphere.hit(ray, 0.001f, 3.0f, record);
    EXPECT_FALSE(hit2);
}

// ========== PLANE TESTS ==========

TEST(PlaneTest, PlaneHitPerpendicular) {
    auto material = std::make_shared<Lambertian>(glm::vec3(0.0f, 1.0f, 0.0f));
    Plane plane(glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), material);
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f));
    
    HitRecord record;
    bool hit = plane.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(record.t, 1.0f, 0.0001f);
    ASSERT_VEC3_NEAR(record.point, glm::vec3(0.0f, -1.0f, 0.0f), 0.0001f);
    ASSERT_VEC3_NEAR(record.normal, glm::vec3(0.0f, 1.0f, 0.0f), 0.0001f);
}

TEST(PlaneTest, PlaneHitAngled) {
    auto material = std::make_shared<Lambertian>(glm::vec3(0.0f, 1.0f, 0.0f));
    Plane plane(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), material);
    
    // Ray going down and forward at 45 degrees
    glm::vec3 direction = glm::normalize(glm::vec3(0.0f, -1.0f, -1.0f));
    Ray ray(glm::vec3(0.0f, 1.0f, 0.0f), direction);
    
    HitRecord record;
    bool hit = plane.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    ASSERT_VEC3_NEAR(record.point, glm::vec3(0.0f, 0.0f, -1.0f), 0.001f);
}

TEST(PlaneTest, PlaneHitParallel) {
    auto material = std::make_shared<Lambertian>(glm::vec3(0.0f, 1.0f, 0.0f));
    Plane plane(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), material);
    
    // Ray parallel to plane
    Ray ray(glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    
    HitRecord record;
    bool hit = plane.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_FALSE(hit);
}

// ========== TRIANGLE TESTS ==========

TEST(TriangleTest, TriangleHitCenter) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    
    // Triangle in XY plane at z = -5
    glm::vec3 v0(-1.0f, -1.0f, -5.0f);
    glm::vec3 v1(1.0f, -1.0f, -5.0f);
    glm::vec3 v2(0.0f, 1.0f, -5.0f);
    Triangle triangle(v0, v1, v2, material);
    
    // Ray hitting center of triangle
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = triangle.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(record.t, 5.0f, 0.0001f);
    ASSERT_VEC3_NEAR(record.point, glm::vec3(0.0f, 0.0f, -5.0f), 0.001f);
}

TEST(TriangleTest, TriangleHitEdge) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    
    glm::vec3 v0(-1.0f, -1.0f, -5.0f);
    glm::vec3 v1(1.0f, -1.0f, -5.0f);
    glm::vec3 v2(0.0f, 1.0f, -5.0f);
    Triangle triangle(v0, v1, v2, material);
    
    // Ray hitting bottom edge
    Ray ray(glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = triangle.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
}

TEST(TriangleTest, TriangleHitMiss) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    
    glm::vec3 v0(-1.0f, -1.0f, -5.0f);
    glm::vec3 v1(1.0f, -1.0f, -5.0f);
    glm::vec3 v2(0.0f, 1.0f, -5.0f);
    Triangle triangle(v0, v1, v2, material);
    
    // Ray missing triangle (too far to the right)
    Ray ray(glm::vec3(5.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = triangle.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_FALSE(hit);
}

// ========== BOX TESTS ==========

TEST(BoxTest, BoxHitFrontFace) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    Box box(glm::vec3(-1.0f, -1.0f, -6.0f), glm::vec3(1.0f, 1.0f, -4.0f), material);
    
    // Ray hitting front face
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = box.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(record.t, 4.0f, 0.0001f);
    ASSERT_VEC3_NEAR(record.point, glm::vec3(0.0f, 0.0f, -4.0f), 0.001f);
    ASSERT_VEC3_NEAR(record.normal, glm::vec3(0.0f, 0.0f, 1.0f), 0.001f);
}

TEST(BoxTest, BoxHitTopFace) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    Box box(glm::vec3(-1.0f, -1.0f, -3.0f), glm::vec3(1.0f, 1.0f, -1.0f), material);
    
    // Ray hitting top face
    Ray ray(glm::vec3(0.0f, 5.0f, -2.0f), glm::vec3(0.0f, -1.0f, 0.0f));
    
    HitRecord record;
    bool hit = box.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(record.t, 4.0f, 0.0001f);
    ASSERT_VEC3_NEAR(record.normal, glm::vec3(0.0f, 1.0f, 0.0f), 0.001f);
}

TEST(BoxTest, BoxHitMiss) {
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    Box box(glm::vec3(-1.0f, -1.0f, -6.0f), glm::vec3(1.0f, 1.0f, -4.0f), material);
    
    // Ray missing box
    Ray ray(glm::vec3(5.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = box.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_FALSE(hit);
}

// ========== SCENE TESTS ==========

TEST(SceneTest, SceneAddAndSize) {
    Scene scene;
    EXPECT_EQ(scene.size(), 0);
    
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -1.0f), 0.5f, material));
    EXPECT_EQ(scene.size(), 1);
    
    scene.add(std::make_shared<Sphere>(glm::vec3(1.0f, 0.0f, -1.0f), 0.3f, material));
    EXPECT_EQ(scene.size(), 2);
}

TEST(SceneTest, SceneClear) {
    Scene scene;
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -1.0f), 0.5f, material));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.0f, 0.0f, -1.0f), 0.3f, material));
    EXPECT_EQ(scene.size(), 2);
    
    scene.clear();
    EXPECT_EQ(scene.size(), 0);
}

TEST(SceneTest, SceneHitClosestObject) {
    Scene scene;
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    
    // Add two spheres at different distances
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f, material));  // Far
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -2.0f), 0.5f, material)); // Near
    
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = scene.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    // Should hit the closer sphere at t = 1.5 (2.0 - 0.5)
    EXPECT_NEAR(record.t, 1.5f, 0.0001f);
}

TEST(SceneTest, SceneHitNoObjects) {
    Scene scene;
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    
    HitRecord record;
    bool hit = scene.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_FALSE(hit);
}

// ========== CAMERA TESTS ==========

TEST(CameraTest, CameraGetRayCenter) {
    Camera camera(
        glm::vec3(0.0f, 0.0f, 0.0f),    // look_from
        glm::vec3(0.0f, 0.0f, -1.0f),   // look_at
        glm::vec3(0.0f, 1.0f, 0.0f),    // vup
        90.0f,                           // vfov
        16.0f / 9.0f                     // aspect_ratio
    );
    
    // Ray through center of image (0.5, 0.5)
    Ray ray = camera.get_ray(0.5f, 0.5f);
    
    ASSERT_VEC3_NEAR(ray.origin, glm::vec3(0.0f, 0.0f, 0.0f), 0.0001f);
    // Should point roughly down -Z
    EXPECT_LT(ray.direction.z, 0.0f);
}

TEST(CameraTest, CameraGetRayCorners) {
    Camera camera(
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, -1.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        90.0f,
        1.0f  // Square aspect ratio for simplicity
    );
    
    // Bottom-left corner
    Ray ray_bl = camera.get_ray(0.0f, 0.0f);
    EXPECT_LT(ray_bl.direction.x, 0.0f);  // Should point left
    EXPECT_LT(ray_bl.direction.y, 0.0f);  // Should point down
    
    // Top-right corner
    Ray ray_tr = camera.get_ray(1.0f, 1.0f);
    EXPECT_GT(ray_tr.direction.x, 0.0f);  // Should point right
    EXPECT_GT(ray_tr.direction.y, 0.0f);  // Should point up
}

TEST(CameraTest, CameraLookAt) {
    // Camera looking at origin from the right
    Camera camera(
        glm::vec3(5.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        90.0f,
        1.0f
    );
    
    Ray ray = camera.get_ray(0.5f, 0.5f);
    
    ASSERT_VEC3_NEAR(ray.origin, glm::vec3(5.0f, 0.0f, 0.0f), 0.0001f);
    // Should point toward -X direction
    EXPECT_LT(ray.direction.x, 0.0f);
}

// ========== MATERIAL TESTS (Basic Structure) ==========
// Note: Full material testing requires implementing scatter() functions
// These tests check that materials can be created and associated

TEST(MaterialTest, LambertianCreation) {
    auto material = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.3f, 0.3f));
    EXPECT_NE(material, nullptr);
}

TEST(MaterialTest, MetalCreation) {
    auto material = std::make_shared<Metal>(glm::vec3(0.8f, 0.8f, 0.8f), 0.3f);
    EXPECT_NE(material, nullptr);
}

TEST(MaterialTest, DielectricCreation) {
    auto material = std::make_shared<Dielectric>(1.5f);
    EXPECT_NE(material, nullptr);
}

// ========== INTEGRATION TESTS ==========

TEST(IntegrationTest, RayTracingPipeline) {
    // Create scene
    Scene scene;
    auto material = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f, material));
    
    // Create camera
    Camera camera(
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, -1.0f),
        glm::vec3(0.0f, 1.0f, 0.0f),
        90.0f,
        16.0f / 9.0f
    );
    
    // Generate ray
    Ray ray = camera.get_ray(0.5f, 0.5f);
    
    // Test intersection
    HitRecord record;
    bool hit = scene.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
    EXPECT_GT(record.t, 0.0f);
}

TEST(IntegrationTest, MultipleObjectScene) {
    Scene scene;
    auto red = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    auto green = std::make_shared<Lambertian>(glm::vec3(0.0f, 1.0f, 0.0f));
    
    // Add multiple objects
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, red));
    scene.add(std::make_shared<Sphere>(glm::vec3(1.0f, 0.0f, -3.0f), 0.5f, green));
    scene.add(std::make_shared<Plane>(glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), green));
    
    EXPECT_EQ(scene.size(), 3);
    
    // Test ray that should hit something
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    HitRecord record;
    bool hit = scene.hit(ray, 0.001f, 1000.0f, record);
    
    EXPECT_TRUE(hit);
}

/**
 * ===================================================================================
 * TESTING GUIDE
 * ===================================================================================
 * 
 * To run these tests:
 * 1. Build your project with tests enabled
 * 2. Run: ./build/tests/test_raytracer
 * 3. Or use: ctest in the build directory
 * 
 * Test Organization:
 * - Ray tests: Basic ray functionality
 * - HitRecord tests: Face normal calculation
 * - Sphere tests: Ray-sphere intersection with new architecture
 * - Plane tests: Ray-plane intersection
 * - Triangle tests: Möller-Trumbore algorithm
 * - Box tests: Slab method for AABB
 * - Scene tests: Scene management and closest-hit
 * - Camera tests: Ray generation and look-at
 * - Material tests: Material creation (scatter tests require implementation)
 * - Integration tests: End-to-end pipeline
 * 
 * Implementation Order (matching Phase 1 tasks):
 * 1. Run tests initially - most will fail
 * 2. Implement HitRecord::set_face_normal() - fixes HitRecord tests
 * 3. Implement Sphere::hit() - fixes Sphere tests
 * 4. Implement Scene methods - fixes Scene tests
 * 5. Implement Camera - fixes Camera tests
 * 6. As you implement each primitive, its tests will pass
 * 
 * Debugging Failed Tests:
 * - Read the test output carefully
 * - ASSERT_VEC3_NEAR shows which component differs
 * - Add print statements in your implementation
 * - Use a debugger to step through the code
 * - Start with simple cases (perpendicular rays)
 * 
 * Adding Your Own Tests:
 * - Copy existing test structure
 * - Test edge cases (grazing angles, corners, etc.)
 * - Test error conditions
 * - Test boundary values (t_min, t_max)
 * 
 * ===================================================================================
 */
