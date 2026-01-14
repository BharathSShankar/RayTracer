# CPU Ray Tracer

A from-scratch CPU-based ray tracer implementation in C++ with clean architecture and extensible design.

## ✨ Features

**Phase 1-4 Complete:**
- ✅ Multiple geometric primitives (Sphere, Plane, Triangle, Box)
- ✅ Configurable look-at camera with FOV control
- ✅ Polymorphic architecture for easy extensibility
- ✅ Scene composition and management
- ✅ Material system (Lambertian, Metal, Dielectric)
- ✅ Recursive ray tracing with realistic lighting
- ✅ Anti-aliasing via multi-sampling
- ✅ Gamma correction for proper color output
- ✅ Depth of field (defocus blur)
- ✅ Interactive scene switching (8 demo scenes)

**Next: Phase 5 - Optimization:**
- 🔜 Multithreading for faster rendering
- 🔜 Bounding Volume Hierarchy (BVH) for acceleration
- 🔜 Progressive rendering

## 🚀 Quick Start

### Build and Run
```bash
mkdir build && cd build
cmake ..
make
./RayTracer
```

### Controls
- **1-8**: Switch between different demo scenes
- **ESC**: Exit application

### Demo Scenes
1. **Basic spheres** - Diffuse materials
2. **Metal showcase** - Reflective surfaces
3. **Classic three-sphere** - Metal + diffuse
4. **Pyramid** - Triangle primitives
5. **Boxes** - AABB primitives with mixed materials
6. **Mixed primitives** - All geometry types
7. **Glass showcase** - Dielectric materials (glass, water, diamond)
8. **All materials** - Diffuse, metal, and glass together

## 📁 Project Structure

```
RayTracer/
├── src/                    # Source code (clean, production-ready)
│   ├── main.cpp           # Entry point with scene compositions
│   ├── Ray.h              # Ray class
│   ├── Hittable.h         # Abstract base for all primitives
│   ├── Sphere.h           # Sphere primitive
│   ├── Plane.h            # Infinite plane primitive
│   ├── Triangle.h         # Triangle primitive (Möller-Trumbore)
│   ├── Box.h              # AABB primitive (slab method)
│   ├── Scene.h            # Scene container
│   ├── Camera.h           # Look-at camera with DOF
│   └── Material.h         # Material system (Lambertian, Metal, Dielectric)
│
├── docs/                   # Comprehensive documentation
│   ├── README.md          # Documentation index
│   ├── next-steps.md      # Phase 5 roadmap and future features
│   ├── primitives-reference.md    # Math & algorithms
│   ├── camera-and-architecture.md # Design & patterns
│   └── phase-1-2-guide.md # Original implementation guide
│
└── tests/                  # Unit tests
```

## 📚 Documentation

All educational content and roadmaps are in [`docs/`](docs/):

- **[docs/next-steps.md](docs/next-steps.md)** - Phase 5 roadmap and advanced features
- **[docs/primitives-reference.md](docs/primitives-reference.md)** - Mathematical details & algorithms
- **[docs/camera-and-architecture.md](docs/camera-and-architecture.md)** - System design & patterns
- **[docs/phase-1-2-guide.md](docs/phase-1-2-guide.md)** - Original learning guide

## 🎯 Current Status

### ✅ Completed: Phase 1 & 2 - Geometry & Architecture
- [x] Basic ray-object intersection
- [x] Multiple primitive types (Sphere, Plane, Triangle, Box)
- [x] Polymorphic architecture
- [x] Camera system with configurable FOV
- [x] Scene management
- [x] Normal-based visualization

### ✅ Completed: Phase 3 - Materials & Lighting
- [x] Lambertian (diffuse) material system
- [x] Metal (reflective) materials with fuzz control
- [x] Dielectric (glass) materials with refraction
- [x] Recursive ray tracing
- [x] Realistic light transport
- [x] Schlick approximation for Fresnel effect

### ✅ Completed: Phase 4 - Image Quality
- [x] Anti-aliasing via multi-sampling (configurable samples per pixel)
- [x] Gamma correction (linear to sRGB)
- [x] Depth of field with aperture control
- [x] Defocus blur for realistic camera effects

### 🚧 Next: Phase 5 - Optimization
See [`docs/next-steps.md`](docs/next-steps.md) for your complete checklist.

**Immediate next steps:**
1. Implement multithreading for parallel rendering
2. Build BVH acceleration structure
3. Add progressive rendering for better UX

## 🛠 Technologies

- **Language:** C++17
- **Math:** GLM (OpenGL Mathematics)
- **Rendering:** SDL2 (window & display)
- **Build:** CMake

## 🎨 Rendering Capabilities

The ray tracer currently supports:

**Materials:**
- **Lambertian (Diffuse)** - Matte surfaces with natural shading
- **Metal** - Reflective surfaces with configurable fuzz
- **Dielectric** - Glass, water, diamond with realistic refraction

**Effects:**
- **Recursive Ray Tracing** - Realistic light bounces (up to 100 depth)
- **Anti-Aliasing** - Smooth edges via multi-sampling (250 samples/pixel)
- **Gamma Correction** - Proper sRGB color space conversion
- **Depth of Field** - Camera blur simulation with aperture control
- **Sky Gradient** - Procedural background

**Primitives:**
- **Sphere** - Quadratic equation solving
- **Plane** - Dot product intersection
- **Triangle** - Möller-Trumbore algorithm
- **Box (AABB)** - Slab method intersection

## 🏗 Architecture Highlights

**Polymorphic Design:**
```cpp
class Hittable {  // Base interface
    virtual bool hit(...) = 0;
};

class Sphere : public Hittable { ... };
class Triangle : public Hittable { ... };
// Easy to add new primitives!
```

**Material System:**
```cpp
class Material {
    virtual bool scatter(...) = 0;
};

class Lambertian : public Material { ... };
class Metal : public Material { ... };
class Dielectric : public Material { ... };
```

**Smart Pointers:**
- Materials shared via `std::shared_ptr`
- Automatic memory management
- No manual cleanup needed

**Composite Pattern:**
- `Scene` IS-A `Hittable`
- Enables recursive composition

## 📖 Learning Resources

- **Ray Tracing in One Weekend** - Peter Shirley (FREE online)
- **Scratchapixel.com** - Best graphics math tutorials
- **Physically Based Rendering** - Pharr, Jakob, Humphreys
- See [`docs/next-steps.md`](docs/next-steps.md) for complete resource list

## 🚧 Roadmap

**Phase 5: Optimization** ⬅️ Current Focus
- Multithreading with thread pool
- BVH acceleration structure
- Progressive rendering

**Future Advanced Features:**
- Textures (image and procedural)
- Mesh loading (OBJ format)
- More primitives (cylinder, cone, torus)
- Advanced materials (emissive, subsurface scattering)
- Motion blur and camera animation
- GPU acceleration (CUDA/OpenCL)

## ⚙️ Configuration

Adjust rendering parameters in [`src/main.cpp`](src/main.cpp:1):

```cpp
const int SCREEN_WIDTH = 800;        // Image width
const int SCREEN_HEIGHT = 600;       // Image height
const int MAX_DEPTH = 100;           // Ray bounce limit
const int SAMPLES_PER_PIXEL = 250;   // Anti-aliasing samples
```

Camera settings:
```cpp
Camera camera(
    glm::vec3(-2.0f, 1.5f, 1.0f),  // Camera position
    glm::vec3(0.0f, 0.0f, -3.0f),  // Look at point
    glm::vec3(0.0f, 1.0f, 0.0f),   // Up vector
    60.0f,                          // Vertical FOV (degrees)
    ASPECT_RATIO,                   // Aspect ratio
    0.1f,                           // Aperture (0.0 = no DOF)
    distance_to_focus               // Focus distance
);
```

## 🎉 Acknowledgments

Based on "Ray Tracing in One Weekend" series by Peter Shirley and the ray tracing community's accumulated knowledge.

---

**Ready for Phase 5?** Check [`docs/next-steps.md`](docs/next-steps.md) for optimization roadmap! 🚀
