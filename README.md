# CPU Ray Tracer Project

A complete CPU-based ray tracer implementation in C++ using SDL2 for window management and GLM for vector mathematics. This project demonstrates fundamental ray tracing concepts with comprehensive documentation and unit tests.

## 📋 Overview

This project implements a fully functional ray tracer that renders 3D spheres with:
- ✅ Ray-sphere intersection using quadratic equation solving
- ✅ Surface normal calculation and visualization
- ✅ Perspective camera model with configurable viewport
- ✅ Blue-to-white gradient background
- ✅ Normal-based coloring for visual debugging
- ✅ Complete unit test suite with 11 test cases

### Concepts Implemented
- **Vector Mathematics**: Dot product, normalization via GLM
- **Linear Algebra**: Ray equations (P(t) = origin + t*direction), quadratic solving
- **3D Graphics**: Perspective camera, image plane, coordinate systems
- **Ray Tracing**: Closest-hit detection, surface normals, color mapping
- **Software Engineering**: Unit testing, CMake build system, comprehensive documentation

## 🏗️ Project Structure

```
RayTracer/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
├── src/
│   ├── main.cpp            # Main ray tracer logic and rendering loop
│   ├── Ray.h               # Ray class (origin + direction)
│   └── Sphere.h            # Sphere class with intersection math
└── build/                  # Build directory (generated)
```

## 🛠️ Prerequisites

### macOS (Homebrew)
```bash
# Install SDL2
brew install sdl2

# Install GLM (OpenGL Mathematics)
brew install glm
```

### Linux (Ubuntu/Debian)
```bash
sudo apt-get update
sudo apt-get install libsdl2-dev libglm-dev
```

### Windows
- For SDL2: Download from [SDL2 Releases](https://github.com/libsdl-org/SDL/releases)
- For GLM: Download from [GLM Releases](https://github.com/g-truc/glm/releases)

## 🚀 Building and Running

### Build the Project
```bash
# Navigate to project directory
cd RayTracer

# Create build directory if it doesn't exist
mkdir -p build
cd build

# Configure with CMake
cmake ..

# Build
make

# Run the executable
./MyExecutable
```

### Expected Output
- A window should open displaying the rendered scene
- Initially, you'll see a blue-to-white gradient (background)
- Once you implement the TODOs, you'll see spheres in the scene
- Press ESC or close the window to exit

## ✅ Implementation Details

All core functionality has been fully implemented:

### 1. Core Ray Class ([`src/Ray.h`](src/Ray.h))
- ✅ **`Ray::at(float t)`** - Calculates point along ray
  - Implementation: `return origin + t * direction`
  - Returns the 3D position at parameter `t` using the parametric ray equation
  - Tested for positive, negative, and zero t values

### 2. Sphere Intersection ([`src/Sphere.h`](src/Sphere.h))
- ✅ **`Sphere::intersect()`** - Ray-sphere intersection test
  - Solves quadratic equation using optimized discriminant formula
  - Calculates: `a = direction·direction`, `b = oc·direction`, `c = oc·oc - r²`
  - Discriminant: `Δ = b² - ac`
  - Returns closest valid positive `t` value in range [t_min, t_max]
  - Handles edge cases: miss, tangent, inside sphere, behind ray
  
- ✅ **`Sphere::normal_at()`** - Calculates surface normal
  - Implementation: `return normalize(point - center)`
  - Returns outward-pointing unit vector perpendicular to surface
  - Used for normal-based visualization and shading

### 3. Camera Ray Generation ([`src/main.cpp`](src/main.cpp))
- ✅ **`Camera::get_ray(float u, float v)`** - Generates camera rays
  - Calculates point on image plane: `lower_left_corner + u*horizontal + v*vertical`
  - Creates ray from camera origin through that point
  - Properly handles coordinate system conversion (SDL top-left to camera bottom-left)

### 4. Ray Tracing Logic ([`src/main.cpp`](src/main.cpp))
- ✅ **`trace_ray()`** - Main color function
  - Implements closest-hit algorithm with O(n) sphere testing
  - Calculates surface normal at intersection point
  - Maps normals [-1,1] to RGB colors [0,1] for visualization
  - Returns blue-to-white gradient for background when no hit

## 📚 Mathematical Reference

### Ray Equation
```
P(t) = A + t*b
where:
  P(t) = point along ray at parameter t
  A    = ray origin
  b    = ray direction
  t    = scalar parameter (distance)
```

### Ray-Sphere Intersection
```
Sphere: ||P - C||² = r²
Substitute ray equation:
  ||A + t*b - C||² = r²
  
Expand to quadratic form:
  a*t² + b*t + c = 0
  where:
    a = b·b
    b = 2*(A-C)·b
    c = (A-C)·(A-C) - r²
    
Discriminant: Δ = b² - 4ac
  Δ < 0: No intersection
  Δ = 0: One intersection (tangent)
  Δ > 0: Two intersections
  
Solution: t = (-b ± √Δ) / 2a
```

### Surface Normal
```
For sphere centered at C, normal at point P:
  N = normalize(P - C)
```

## 🎨 Customization Ideas

Once you've implemented the core functionality:

1. **Add More Spheres**
   - Edit `create_scene()` in [`main.cpp`](src/main.cpp)
   - Try different positions, sizes, and colors

2. **Add Lighting**
   - Implement Lambert's cosine law: `color = max(0, N·L)`
   - Add point lights to the scene

3. **Add Shadows**
   - Cast shadow rays from hit points to lights
   - Check if path is blocked by other objects

4. **Add Reflections**
   - Calculate reflected ray direction
   - Recursively trace reflected rays
   - Blend colors based on material properties

5. **Anti-aliasing**
   - Sample multiple rays per pixel
   - Average the results for smoother edges

## 📖 Key Concepts Explained

### Why GLM?
GLM (OpenGL Mathematics) is a header-only C++ library that provides:
- Efficient vector and matrix operations
- SIMD optimizations when available
- Syntax similar to GLSL (OpenGL Shading Language)
- No linking required - just include headers

### Coordinate System
```
Right-handed coordinate system:
  +X → Right
  +Y → Up
  +Z → Towards camera (out of screen)
  
Camera looks in -Z direction (into screen)
```

### Color Mapping
- Normals range from [-1, 1]
- Colors range from [0, 1]
- Conversion: `color = 0.5 * (normal + vec3(1.0))`

## 🐛 Troubleshooting

### GLM Not Found
```bash
# Install GLM via Homebrew
brew install glm

# Or download manually and update CMakeLists.txt
```

### SDL2 Errors
```bash
# Check SDL2 installation
brew info sdl2

# Reinstall if needed
brew reinstall sdl2
```

### Build Errors
```bash
# Clean build directory
cd build
rm -rf *
cmake ..
make
```

### Black Screen or No Window
- Check that all TODO functions are implemented
- Verify spheres are positioned in front of camera (negative Z)
- Check console for error messages

## 📈 Performance Tips

1. **Profile First**: Use instruments or profilers to find bottlenecks
2. **Multi-threading**: Parallelize the pixel loop with OpenMP or std::thread
3. **SIMD**: GLM provides SIMD support when enabled
4. **BVH**: For many objects, use bounding volume hierarchies
5. **Early Ray Termination**: Track closest `t` and early-exit

## 🎓 Learning Resources

- **Ray Tracing in One Weekend** by Peter Shirley
  - Excellent beginner resource
  - Free online: https://raytracing.github.io/

- **Scratchapixel**
  - Comprehensive graphics tutorials
  - https://www.scratchapixel.com/

- **GLM Documentation**
  - https://github.com/g-truc/glm

## 📝 License

This is a learning project. Feel free to use and modify as needed.

## 🤝 Contributing

This is a skeleton project for learning. Implement the TODOs and experiment!

## 📧 Next Steps

1. ✅ Install dependencies (SDL2, GLM)
2. ✅ Build the project
3. ✅ Run and verify window opens
4. 🔨 Implement [`Ray::at()`](src/Ray.h)
5. 🔨 Implement [`Sphere::intersect()`](src/Sphere.h)
6. 🔨 Implement [`Sphere::normal_at()`](src/Sphere.h)
7. 🔨 Implement [`Camera::get_ray()`](src/main.cpp)
8. 🔨 Implement [`trace_ray()`](src/main.cpp)
9. 🎉 See your first rendered sphere!
10. 🚀 Add more features and experiment

---

**Happy Ray Tracing! 🌟**
