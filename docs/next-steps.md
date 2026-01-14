# Ray Tracer - Next Steps Checklist

## ✅ Completed: Phase 1 & 2

- [x] Basic geometry primitives (Sphere, Plane, Triangle, Box)
- [x] Camera system with configurable FOV and position
- [x] Scene composition and management
- [x] Polymorphic architecture
- [x] Normal visualization
- [x] Multiple scene compositions

---

## ✅ Completed: Phase 3 - Materials and Lighting

### Core Material System

- [x] **Implement random_unit_vector() helper**
  - Rejection sampling method
  - Returns random point on unit sphere
  - Used for diffuse scattering

- [x] **Implement Lambertian::scatter()**
  - Random hemisphere sampling around normal
  - Direction: `normal + random_unit_vector()`
  - Attenuation: surface albedo color
  - Always returns true (diffuse always scatters)

- [x] **Update trace_ray() for recursive tracing**
  - Add depth parameter (limit recursion)
  - Bounce rays when material scatters
  - Accumulate color: `attenuation * trace_ray(scattered, depth-1)`
  - Return black if max depth reached

- [x] **Implement Metal::scatter()**
  - Calculate reflected direction: `reflect(incident, normal)`
  - Add fuzz: `reflected + fuzz * random_in_unit_sphere()`
  - Check if scattered ray is above surface
  - Attenuation: metal albedo

- [x] **Implement Dielectric::scatter()** [ADVANCED]
  - Calculate refraction ratio based on front_face
  - Use Snell's law: `glm::refract()`
  - Handle total internal reflection
  - Implement Schlick approximation for realistic glass
  - Randomly choose between reflection/refraction

### Testing Materials

- [x] Create scene with Lambertian spheres (diffuse)
- [x] Create scene with Metal spheres (shiny)
- [x] Create scene with Dielectric spheres (glass)
- [x] Mix different materials in one scene

---

## ✅ Completed: Phase 4 - Image Quality

### Anti-Aliasing

- [x] **Add samples_per_pixel parameter**
  - Typically 10-100 samples
  - More samples = smoother but slower

- [x] **Implement multi-sampling in render loop**
  - For each pixel, take N samples
  - Add random jitter: `(i + random()) / width`
  - Average all sample colors
  - Divide by samples_per_pixel

- [x] **Add random number generation**
  - `#include <random>`
  - Create `std::mt19937` generator
  - `std::uniform_real_distribution<float>`

### Gamma Correction

- [x] **Apply gamma correction to output**
  - Linear to sRGB: `color_out = sqrt(color_linear)`
  - Or: `color_out = pow(color_linear, 1.0/2.2)`
  - Apply before converting to RGB[0-255]

### Optional: Depth of Field

- [x] Add aperture and focus_distance to Camera
- [x] Implement defocus disk sampling
- [x] Offset ray origin within lens aperture
- [x] Focus rays at focal distance

---

## 📋 Phase 5: Optimization

### Multithreading

- [ ] **Divide work into chunks**
  - Scanlines, tiles, or pixel ranges
  - Each thread processes independent work

- [ ] **Implement thread pool**
  - `std::thread` or OpenMP
  - Typically use `std::thread::hardware_concurrency()`
  - Join all threads before finalizing

- [ ] **Parallelize render loop**
  - Each thread writes to different framebuffer region
  - Avoid false sharing (padding)

### Bounding Volume Hierarchy (BVH) [ADVANCED]

- [ ] **Implement AABB class**
  - Axis-aligned bounding box
  - Used for BVH nodes
  - Fast intersection test

- [ ] **Build BVH tree**
  - Recursively split objects by spatial position
  - Choose split axis (longest, alternating, or SAH)
  - Store left/right children

- [ ] **Traverse BVH**
  - Test ray against node's bounding box
  - Only recurse if box is hit
  - Reduces O(n) to O(log n)

### Progressive Rendering

- [ ] Render at low samples first
- [ ] Display partial results
- [ ] Increase samples over time
- [ ] Better user experience

---

## 📋 Advanced Features

### Textures

- [ ] Add texture coordinates to primitives
- [ ] Implement texture mapping
- [ ] Image textures (load PNG/JPG)
- [ ] Procedural textures (checker, noise)

### Mesh Loading

- [ ] Parse OBJ file format
- [ ] Create triangles from mesh data
- [ ] Support vertex normals (smooth shading)
- [ ] Build BVH for mesh

### More Primitives

- [ ] Cylinder
- [ ] Cone
- [ ] Torus
- [ ] CSG operations (union, intersection, subtraction)

### Advanced Materials

- [ ] Emissive materials (lights)
- [ ] Subsurface scattering
- [ ] Anisotropic reflection
- [ ] Physically-based BRDF

### Camera Features

- [ ] Motion blur
- [ ] Orthographic projection
- [ ] Camera animation/keyframes
- [ ] Fisheye lens

---

## 🎯 Current Focus: Phase 5 - Optimization

**Immediate next steps:**
1. Implement multithreading for parallel rendering
2. Build BVH acceleration structure for faster ray-scene intersection
3. Add progressive rendering for better user experience

**Expected outcome:**
- Significantly faster render times (5-10x speedup with multithreading)
- Support for complex scenes with thousands of objects (via BVH)
- Interactive feedback during rendering (progressive rendering)

---

## 📚 Learning Resources

### Essential Reading
- **Ray Tracing in One Weekend** - Peter Shirley (FREE)
  - Perfect for Phase 3 & 4
  - Step-by-step material implementation
  
- **Ray Tracing: The Next Week** - Peter Shirley
  - Covers BVH, textures, volumes
  
- **Scratchapixel.com**
  - Best math explanations for graphics
  - Detailed ray tracing tutorials

### Advanced References
- **Physically Based Rendering** - Pharr, Jakob, Humphreys
  - Industry standard textbook
  - Deep dive into rendering algorithms
  
- **Intel Intrinsics Guide**
  - For SIMD optimization (Phase 5)
  
- **Embree (Intel)**
  - Study their BVH construction
  - Professional ray tracing kernels

### Code Examples
- **SmallPT** - Global Illumination in 99 lines
- **Ray Tracing Gems** - Collection of optimization techniques

---

## 💡 Tips for Success

### Development Workflow
1. Implement one feature at a time
2. Test incrementally with simple scenes
3. Visualize intermediate results
4. Profile before optimizing
5. Keep educational resources handy

### Debugging Strategies
- Use simple test scenes (single sphere)
- Print intermediate values
- Visualize normals, UVs, depth
- Compare with reference images
- Start with low resolution/samples

### Performance Considerations
- Don't optimize prematurely
- Measure what's actually slow (profiling)
- Multithreading gives biggest gains first
- BVH is essential for complex scenes
- SIMD is advanced optimization

---

## ✨ Stretch Goals

After completing Phases 3-5, consider:

- [ ] Real-time preview (lower quality)
- [ ] Interactive camera control
- [ ] Scene editor/builder
- [ ] Animation rendering
- [ ] Distributed rendering (network)
- [ ] GPU acceleration (CUDA/OpenCL)
- [ ] Spectral rendering
- [ ] Bidirectional path tracing
- [ ] Photon mapping
- [ ] Volumetric rendering (fog, smoke)

---

## 🏆 Milestones

✅ **Phase 1-2 Complete:** Geometry, architecture, camera system
✅ **Phase 3 Complete:** Realistic materials, reflections, glass
✅ **Phase 4 Complete:** Production-quality images with anti-aliasing & DOF
🚧 **Phase 5 In Progress:** Optimization for speed and scalability
**All Phases Complete:** You've built a production ray tracer! 🎉
