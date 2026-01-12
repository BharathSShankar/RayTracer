#pragma once

#include "Hittable.h"
#include <vector>
#include <memory>

/**
 * @brief Scene class - Container for all objects in the scene
 * 
 * The Scene acts as a collection of Hittable objects. It provides a clean
 * interface for adding objects and testing ray intersections against all of them.
 * 
 * LEARNING OBJECTIVES:
 * - Understand container design patterns
 * - Learn about scene management in graphics
 * - Practice using STL containers (std::vector)
 * - Understand the concept of closest-hit searching
 */
class Scene : public Hittable {
private:
    std::vector<std::shared_ptr<Hittable>> objects;  // All objects in the scene
    
public:
    /**
     * @brief Default constructor - creates an empty scene
     */
    Scene() {}
    
    /**
     * @brief Construct scene with initial objects
     * @param objects Initial list of objects
     */
    Scene(const std::vector<std::shared_ptr<Hittable>>& objects) : objects(objects) {}
    
    /**
     * @brief Add an object to the scene
     * @param object The object to add
     * 
     * This is already implemented for you as an example
     */
    void add(std::shared_ptr<Hittable> object) {
        objects.push_back(object);
    }
    
    /**
     * @brief Clear all objects from the scene
     * 
     * TODO: Implement this function
     * 
     * TASK:
     * Remove all objects from the scene
     * 
     * HINT:
     * Use the clear() method of std::vector
     */
    void clear() {
        objects.clear();
    }
    
    /**
     * @brief Get the number of objects in the scene
     * @return Number of objects
     * 
     * TODO: Implement this function
     * 
     * TASK:
     * Return the number of objects in the scene
     * 
     * HINT:
     * Use the size() method of std::vector
     */
    size_t size() const {
        return objects.size(); 
    }
    
    /**
     * @brief Test ray intersection with all objects in the scene
     * @param ray The ray to test
     * @param t_min Minimum valid t value
     * @param t_max Maximum valid t value
     * @param record Output hit record for the closest intersection
     * @return true if ray hit any object, false otherwise
     * 
     * TODO: Implement this function!
     * 
     * ALGORITHM - Closest Hit Search:
     * ===============================
     * 
     * When a ray passes through a scene, it might hit multiple objects.
     * We need to find the CLOSEST intersection (smallest t value).
     * 
     * NAIVE APPROACH (don't do this):
     *   for each object:
     *       if ray hits object:
     *           store this hit
     *   find minimum t among all stored hits
     *   return that hit
     * 
     * EFFICIENT APPROACH (do this):
     *   closest_t = t_max
     *   hit_anything = false
     *   
     *   for each object:
     *       if ray hits object with t < closest_t:
     *           update closest_t to this new t
     *           store this hit in record
     *           hit_anything = true
     *   
     *   return hit_anything
     * 
     * KEY INSIGHT:
     * By updating t_max to the closest hit found so far, we automatically
     * reject any hits that are farther away. This is both correct and efficient!
     * 
     * IMPLEMENTATION STEPS:
     * 
     * 1. Initialize tracking variables:
     *    - bool hit_anything = false
     *    - float closest_so_far = t_max
     *    - HitRecord temp_record (to store each potential hit)
     * 
     * 2. For each object in the scene:
     *    a. Test if ray hits the object with range [t_min, closest_so_far]
     *    b. If it hits:
     *       - Set hit_anything = true
     *       - Update closest_so_far = temp_record.t
     *       - Copy temp_record into record (this is now the closest hit)
     * 
     * 3. Return hit_anything
     * 
     * WHY THIS WORKS:
     * - First hit becomes closest_so_far
     * - Each subsequent hit must be closer to be accepted
     * - The final record contains the closest hit
     * - Objects can be in any order - we still find the closest
     * 
     * HINTS:
     * - Use a range-based for loop: for (const auto& object : objects)
     * - Call object->hit(ray, t_min, closest_so_far, temp_record)
     * - Update closest_so_far each time you find a closer hit
     * - Only copy temp_record to record when you find a valid hit
     * 
     * DEBUGGING TIPS:
     * - Test with just one object first
     * - Test with two overlapping objects - verify closer one is hit
     * - Print t values to see progression of closest_so_far
     * - Verify the returned record has the expected values
     */
    virtual bool hit(const Ray& ray, float t_min, float t_max, HitRecord& record) const override {
        // YOUR CODE HERE
        
        // Step 1: Initialize tracking variables
        bool hit_anything = false;
        float closest_so_far = t_max;
        HitRecord temp_record;

        // Step 2: Loop through all objects
        for (const auto& object: objects) {
            if (object->hit(ray, t_min, closest_so_far, temp_record)) {
                hit_anything = true;
                closest_so_far = temp_record.t;
                record = temp_record; // Update the closest hit record
            }
        }
        // Step 3: Return result
        if (hit_anything) {
            return true;
        }

        return false; // Replace this
    }
    
    /**
     * @brief Access object by index (for debugging/testing)
     * @param index Index of the object
     * @return Shared pointer to the object
     */
    std::shared_ptr<Hittable> operator[](size_t index) const {
        return objects[index];
    }
    
    /**
     * @brief Get iterator to beginning (for range-based for loops)
     */
    auto begin() { return objects.begin(); }
    auto begin() const { return objects.begin(); }
    
    /**
     * @brief Get iterator to end (for range-based for loops)
     */
    auto end() { return objects.end(); }
    auto end() const { return objects.end(); }
};

/**
 * ===================================================================================
 * SCENE DESIGN PATTERNS
 * ===================================================================================
 * 
 * COMPOSITE PATTERN:
 * The Scene class implements the Composite pattern from design patterns literature.
 * - Scene IS-A Hittable (it inherits from Hittable)
 * - Scene HAS-A collection of Hittables
 * - This allows scenes to contain other scenes recursively!
 * 
 * Example of recursive composition:
 *   auto room = std::make_shared<Scene>();
 *   room->add(floor);
 *   room->add(walls);
 *   
 *   auto furniture = std::make_shared<Scene>();
 *   furniture->add(table);
 *   furniture->add(chair);
 *   
 *   auto house = std::make_shared<Scene>();
 *   house->add(room);       // Scene containing Scenes!
 *   house->add(furniture);
 * 
 * ===================================================================================
 * PERFORMANCE CONSIDERATIONS
 * ===================================================================================
 * 
 * LINEAR SEARCH:
 * The current implementation tests every object - O(n) complexity.
 * For small scenes (< 100 objects), this is perfectly fine and fast enough.
 * 
 * For larger scenes, you'd use acceleration structures:
 * 
 * 1. BOUNDING VOLUME HIERARCHY (BVH):
 *    - Build a tree of bounding boxes
 *    - Test boxes before testing objects
 *    - Reduces complexity to O(log n)
 *    - Industry standard for ray tracing
 * 
 * 2. SPATIAL PARTITIONING:
 *    - Divide space into grid or octree
 *    - Only test objects in cells ray passes through
 *    - Good for evenly distributed objects
 * 
 * 3. KD-TREE:
 *    - Binary space partitioning tree
 *    - Adapts to scene geometry
 *    - Fast but complex to build
 * 
 * WHEN TO OPTIMIZE:
 * - Profile first! Measure where time is actually spent
 * - For learning, start simple (linear search)
 * - Add BVH when you have 1000+ objects or notice slowness
 * 
 * ===================================================================================
 * SCENE MANAGEMENT FEATURES
 * ===================================================================================
 * 
 * CURRENT CAPABILITIES:
 * - Add objects
 * - Clear objects
 * - Test ray intersections
 * - Iterate over objects
 * 
 * POTENTIAL EXTENSIONS:
 * 
 * 1. Object removal:
 *    void remove(std::shared_ptr<Hittable> object);
 *    Remove specific object from scene
 * 
 * 2. Object grouping:
 *    void add_group(std::string name, std::vector<std::shared_ptr<Hittable>>);
 *    Organize objects into named groups
 * 
 * 3. Bounding box calculation:
 *    BoundingBox get_bounding_box() const;
 *    Compute axis-aligned bounding box of entire scene
 * 
 * 4. Scene serialization:
 *    void save(std::string filename) const;
 *    void load(std::string filename);
 *    Save/load scene to/from file
 * 
 * 5. Object transforms:
 *    Support for translation, rotation, scaling
 *    Transform objects or entire groups
 * 
 * 6. Level of detail (LOD):
 *    Use simpler objects when far from camera
 *    Switch to detailed models when close
 * 
 * ===================================================================================
 * USAGE EXAMPLES
 * ===================================================================================
 * 
 * Example 1: Simple scene with a few objects
 * 
 *   Scene scene;
 *   
 *   auto red_material = std::make_shared<Lambertian>(vec3(1, 0, 0));
 *   auto blue_material = std::make_shared<Lambertian>(vec3(0, 0, 1));
 *   
 *   scene.add(std::make_shared<Sphere>(vec3(0, 0, -1), 0.5, red_material));
 *   scene.add(std::make_shared<Sphere>(vec3(1, 0, -1), 0.3, blue_material));
 *   scene.add(std::make_shared<Plane>(vec3(0, -1, 0), vec3(0, 1, 0), ground_material));
 * 
 * Example 2: Factory function for complex scenes
 * 
 *   Scene create_cornell_box() {
 *       Scene scene;
 *       
 *       // Red left wall
 *       scene.add(std::make_shared<Plane>(...));
 *       
 *       // Green right wall
 *       scene.add(std::make_shared<Plane>(...));
 *       
 *       // White floor, ceiling, back wall
 *       scene.add(std::make_shared<Plane>(...));
 *       scene.add(std::make_shared<Plane>(...));
 *       scene.add(std::make_shared<Plane>(...));
 *       
 *       // Two boxes
 *       scene.add(std::make_shared<Box>(...));
 *       scene.add(std::make_shared<Box>(...));
 *       
 *       return scene;
 *   }
 * 
 * Example 3: Procedural scene generation
 * 
 *   Scene create_random_spheres() {
 *       Scene scene;
 *       
 *       // Ground plane
 *       scene.add(std::make_shared<Plane>(...));
 *       
 *       // Random spheres
 *       for (int i = 0; i < 100; i++) {
 *           vec3 center = random_position();
 *           float radius = random_radius();
 *           auto material = random_material();
 *           scene.add(std::make_shared<Sphere>(center, radius, material));
 *       }
 *       
 *       return scene;
 *   }
 * 
 * ===================================================================================
 */
