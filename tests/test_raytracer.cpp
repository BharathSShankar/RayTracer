#include <gtest/gtest.h>
#include <glm/glm.hpp>
#include <cmath>

#include "../src/Ray.h"
#include "../src/Sphere.h"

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

// ========== SPHERE TESTS ==========

TEST(SphereTest, SphereNormal) {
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

TEST(SphereTest, SphereNormalOffsetSphere) {
    Sphere sphere(glm::vec3(1.0f, 2.0f, 3.0f), 1.0f);
    
    glm::vec3 n = sphere.normal_at(glm::vec3(1.0f, 3.0f, 3.0f));
    ASSERT_VEC3_NEAR(n, glm::vec3(0.0f, 1.0f, 0.0f), 0.0001f);
}

TEST(SphereTest, RaySphereIntersectionHit) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(t, 4.0f, 0.0001f);
}

TEST(SphereTest, RaySphereIntersectionMiss) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(5.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    EXPECT_FALSE(hit);
}

TEST(SphereTest, RaySphereIntersectionBehind) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    EXPECT_FALSE(hit);
}

TEST(SphereTest, RaySphereIntersectionInside) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, 0.0f), 2.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(t, 2.0f, 0.0001f);  // Should hit at exit point
}

TEST(SphereTest, RaySphereTangent) {
    Ray ray(glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    
    EXPECT_TRUE(hit);
    EXPECT_NEAR(t, 5.0f, 0.0001f);
}

TEST(SphereTest, RaySphereTMinTMax) {
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    float t;
    
    // t is at 4.0, should be within range [0.001, 10.0]
    bool hit1 = sphere.intersect(ray, 0.001f, 10.0f, t);
    EXPECT_TRUE(hit1);
    
    // t is at 4.0, should be outside range [0.001, 3.0]
    bool hit2 = sphere.intersect(ray, 0.001f, 3.0f, t);
    EXPECT_FALSE(hit2);
}

// ========== INTEGRATION TEST ==========

TEST(IntegrationTest, RayAtIntersection) {
    // Create ray and sphere
    Ray ray(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
    Sphere sphere(glm::vec3(0.0f, 0.0f, -5.0f), 1.0f);
    
    // Find intersection
    float t;
    bool hit = sphere.intersect(ray, 0.001f, 1000.0f, t);
    EXPECT_TRUE(hit);
    
    // Calculate hit point
    glm::vec3 hit_point = ray.at(t);
    ASSERT_VEC3_NEAR(hit_point, glm::vec3(0.0f, 0.0f, -4.0f), 0.0001f);
    
    // Calculate normal
    glm::vec3 normal = sphere.normal_at(hit_point);
    ASSERT_VEC3_NEAR(normal, glm::vec3(0.0f, 0.0f, 1.0f), 0.0001f);
}

// ========== EXAMPLE TEST FOR ORDER BOOK ==========
// Uncomment when you have an OrderBook class

// TEST(OrderBookTest, PricePriority) {
//     OrderBook book;
//     book.addOrder(100, 10); // Price 100, Qty 10
//     book.addOrder(101, 5);  // Price 101, Qty 5
//     EXPECT_EQ(book.getBestBid(), 101);
// }
