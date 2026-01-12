# CPU Ray Tracer

A from-scratch CPU-based ray tracer implementation in C++ with clean architecture and extensible design.

## ✨ Features

**Phase 1-2 Complete:**
- ✅ Multiple geometric primitives (Sphere, Plane, Triangle, Box)
- ✅ Configurable look-at camera with FOV control
- ✅ Polymorphic architecture for easy extensibility
- ✅ Scene composition and management
- ✅ Normal visualization rendering
- ✅ Multiple example scenes

**Coming in Phase 3-5:**
- 🔜 Material system (Lambertian, Metal, Dielectric)
- 🔜 Recursive ray tracing with realistic lighting
- 🔜 Anti-aliasing and gamma correction
- 🔜 Multithreading optimization
- 🔜 Bounding Volume Hierarchy (BVH)

## 🚀 Quick Start

### Build and Run
```bash
mkdir build && cd build
cmake ..
make
./RayTracer
```

### Try Different Scenes
Edit [`src/main.cpp`](src/main.cpp) and uncomment different scene functions:
```cpp
Scene create_scene() {
    // return create_basic_scene();
    // return create_pyramid_scene();
    // return create_box_scene();
    return create_mixed_scene();  // Current
    // return create_cornell_box_scene();
}
```

## 📁 Project Structure

```
RayTracer/
├── src/                    # Source code (clean, focused)
│   ├── main.cpp           # Entry point with scene compositions
│   ├── Ray.h              # Ray class
│   ├── Hittable.h         # Abstract base for all primitives
│   ├── Sphere.h           # Sphere primitive
│   ├── Plane.h            # Infinite plane primitive
│   ├── Triangle.h         # Triangle primitive (Möller-Trumbore)
│   ├── Box.h              # AABB primitive (slab method)
│   ├── Scene.h            # Scene container
│   ├── Camera.h           # Look-at camera
│   └── Material.h         # Material system (Phase 3)
│
├── docs/                   # Comprehensive documentation
│   ├── README.md          # Documentation index
│   ├── next-steps.md      # Your roadmap for Phase 3-5
│   ├── primitives-reference.md    # Math & algorithms
│   ├── camera-and-architecture.md # Design & patterns
│   └── phase-1-2-guide.md # Original implementation guide
│
└── tests/                  # Unit tests
```

## 📚 Documentation

All educational content has been moved to [`docs/`](docs/):

- **[docs/next-steps.md](docs/next-steps.md)** - Complete roadmap for Phases 3-5
- **[docs/primitives-reference.md](docs/primitives-reference.md)** - Mathematical details & algorithms
- **[docs/camera-and-architecture.md](docs/camera-and-architecture.md)** - System design & patterns
- **[docs/phase-1-2-guide.md](docs/phase-1-2-guide.md)** - Original learning guide

Code files are now concise and implementation-focused. Check the docs for detailed explanations!

## 🎯 Current Status

### Completed: Phase 1 & 2
- [x] Basic ray-object intersection
- [x] Multiple primitive types
- [x] Polymorphic architecture
- [x] Camera system
- [x] Scene management
- [x] Normal-based visualization

### Next: Phase 3 - Materials
See [`docs/next-steps.md`](docs/next-steps.md) for your complete checklist.

**Immediate next steps:**
1. Implement `random_unit_vector()` helper
2. Implement `Lambertian::scatter()`
3. Update `trace_ray()` for recursive bounces

## 🛠 Technologies

- **Language:** C++17
- **Math:** GLM (OpenGL Mathematics)
- **Rendering:** SDL2 (window & display)
- **Build:** CMake

## 🎨 Example Scenes

The project includes several pre-built scenes to test different primitives:

1. **Basic Scene** - Spheres and ground plane
2. **Pyramid Scene** - Triangle mesh forming a pyramid
3. **Box Scene** - AABB platforms and structures
4. **Mixed Scene** - All primitives combined (current default)
5. **Cornell Box** - Classic ray tracing test scene

## 📖 Learning Resources

- **Ray Tracing in One Weekend** - Peter Shirley (FREE online)
- **Scratchapixel.com** - Best graphics math tutorials
- **Physically Based Rendering** - Pharr, Jakob, Humphreys
- See [`docs/next-steps.md`](docs/next-steps.md) for complete resource list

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

**Smart Pointers:**
- Materials shared via `std::shared_ptr`
- Automatic memory management
- No manual cleanup needed

**Composite Pattern:**
- `Scene` IS-A `Hittable`
- Enables recursive composition

## 🔍 Key Algorithms

- **Sphere:** Quadratic equation solving
- **Plane:** Dot product intersection
- **Triangle:** Möller-Trumbore algorithm
- **Box:** Slab method for AABB
- **Scene:** Closest-hit search

All algorithms detailed in [`docs/primitives-reference.md`](docs/primitives-reference.md)

## 🚧 Roadmap

**Phase 3:** Materials & Lighting
- Lambertian (diffuse) materials
- Metal (reflective) materials  
- Dielectric (glass) materials
- Recursive ray tracing

**Phase 4:** Image Quality
- Anti-aliasing (multi-sampling)
- Gamma correction
- Depth of field (optional)

**Phase 5:** Optimization
- Multithreading
- BVH acceleration structure
- Progressive rendering

## 📝 Notes

- Code is clean and focused - docs have all the details
- Start with simple scenes when testing new features
- Profile before optimizing
- Read the math in docs when stuck

## 🎉 Acknowledgments

Based on "Ray Tracing in One Weekend" series by Peter Shirley and the ray tracing community's accumulated knowledge.

---

**Ready to continue?** Check [`docs/next-steps.md`](docs/next-steps.md) for your Phase 3 roadmap! 🚀
