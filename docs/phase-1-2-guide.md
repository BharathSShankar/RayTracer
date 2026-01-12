# Ray Tracer Implementation TODO List

## PHASE 1: BASIC GEOMETRY (Start Here!)

- [x] Implement `HitRecord::set_face_normal()` in `src/Hittable.h`
  - Understand front face vs back face
  - Use dot product to determine direction

- [x] Implement `Sphere::hit()` in `src/Sphere.h`
  - Copy your working intersection code
  - Adapt to fill HitRecord
  - Test with a single sphere
 
- [x] Implement `Scene::hit()` in `src/Scene.h`
  - Closest-hit search algorithm
  - Test with multiple spheres

- [x] Implement `Scene::clear()` and `Scene::size()` in `src/Scene.h`
  - Simple helper functions

- [x] Implement `Camera` constructor in `src/Camera.h`
  - Build orthonormal basis (u, v, w)
  - Calculate viewport dimensions
  - Test different positions and FOV

- [x] Implement `Camera::get_ray()` in `src/Camera.h`
  - Simple interpolation
  - Same as before

- [x] Update `trace_ray()` in `src/main.cpp`
  - Use Scene::hit()
  - Extract normal from HitRecord
  - For now, just visualize normals

- [x] Implement `create_scene()` in `src/main.cpp`
  - Create materials
  - Add multiple spheres
  - Add ground plane or large sphere

**Milestone: At this point, you should see colored spheres!**

---

## PHASE 2: MORE PRIMITIVES

- [x] Implement `Plane::hit()` in `src/Plane.h`
  - Ray-plane intersection
  - Test with ground plane

- [x] Implement `Triangle::hit()` in `src/Triangle.h`
  - Möller-Trumbore algorithm
  - Test with a single triangle
  - Build simple shapes from triangles

- [x] Implement `Box::hit()` in `src/Box.h`
  - Slab method
  - Test with cube
  - Create room from boxes

- [ ] Create complex scenes
  - Mix different primitives
  - Experiment with compositions

---

## PHASE 3: MATERIALS AND LIGHTING

- [ ] Implement `Lambertian::scatter()` in `src/Material.h`
  - Random hemisphere sampling
  - Implement `random_unit_vector()` helper
  - Test with diffuse spheres

- [ ] Add recursive ray tracing to `trace_ray()`
  - Depth limit for recursion
  - Accumulate color through bounces
  - Attenuate by material color

- [ ] Implement `Metal::scatter()` in `src/Material.h`
  - Perfect reflection
  - Add fuzz parameter
  - Test with shiny spheres

- [ ] Implement `Dielectric::scatter()` in `src/Material.h` [ADVANCED]
  - Snell's law refraction
  - Total internal reflection
  - Schlick approximation
  - Test with glass spheres

---

## PHASE 4: IMAGE QUALITY

- [ ] Add anti-aliasing
  - Multiple samples per pixel
  - Random jitter within pixel
  - Average colors

- [ ] Add gamma correction
  - sqrt() for gamma 2.0
  - Better color reproduction

- [ ] Add depth of field (optional)
  - Lens simulation
  - Aperture size
  - Focal distance

---

## PHASE 5: OPTIMIZATION

- [ ] Add multithreading
  - Parallelize scanlines
  - Use std::thread or OpenMP
  - Massive speedup

- [ ] Add BVH (Bounding Volume Hierarchy) [ADVANCED]
  - Build tree of bounding boxes
  - Logarithmic intersection testing
  - Handle 1000s of objects

- [ ] Progressive rendering
  - Show partial results
  - Increase samples over time
  - Better user experience

---

## Learning Resources

### Recommended Reading
- "Ray Tracing in One Weekend" by Peter Shirley (FREE online!)
- "Physically Based Rendering" by Pharr & Humphreys
- Scratchapixel.com ray tracing lessons

### C++ Concepts to Understand
- Inheritance and polymorphism
- Virtual functions and vtables
- Smart pointers (shared_ptr, unique_ptr)
- STL containers (vector)
- Templates and generic programming

### Math Concepts
- Vector operations (dot product, cross product)
- Ray-object intersection
- Coordinate systems and transformations
- Probability and Monte Carlo integration
- Lighting equations (BRDF, rendering equation)

### Graphics Concepts
- Camera models and projection
- Shading and materials
- Anti-aliasing techniques
- Acceleration structures
- Physically-based rendering

---

## Debugging Tips

### Common Issues

**Black screen:**
- Check if scene has objects
- Verify objects are in front of camera (negative Z)
- Print ray directions
- Test intersection functions independently

**Wrong colors:**
- Check normal calculation
- Verify color conversion (0-1 to 0-255)
- Test with simple known colors

**Spheres in wrong position:**
- Review coordinate system
- Check camera look_at vs look_from
- Verify normal directions

**Slow rendering:**
- Normal for CPU ray tracing!
- Reduce resolution while testing
- Add progress indicators
- Consider multithreading

### Testing Strategy
1. Start simple (one sphere)
2. Add complexity gradually
3. Test each feature independently
4. Use known test cases
5. Visualize intermediate results

---

## Notes

This architecture gives you:
- ✓ Clean separation of concerns
- ✓ Easy extensibility
- ✓ Type safety through C++
- ✓ Professional code organization
- ✓ Opportunity to learn advanced C++

Take your time implementing each piece. Understanding WHY things work is more important than getting them to work quickly.

Good luck, and enjoy building your ray tracer!
