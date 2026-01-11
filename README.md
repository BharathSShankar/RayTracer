# CPU Ray Tracer Project

A skeletal CPU-based ray tracer implementation in C++ using SDL2 for window management and GLM for vector mathematics. This project is designed as a learning resource with comprehensive documentation and TODO markers for hands-on implementation.

## 📋 Overview

This project implements a basic ray tracer that can render 3D spheres with:
- Ray-sphere intersection calculations
- Surface normal visualization
- Simple camera model
- Background gradient

### Concepts Covered
- **Vector Mathematics**: Dot product, cross product, normalization
- **Linear Algebra**: Ray equations, quadratic solving
- **3D Graphics**: Camera models, coordinate systems
- **Ray Tracing**: Intersection tests, surface normals, color mapping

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

## ✅ Implementation Checklist

The project contains several TODO markers that you need to implement. Here's the recommended order:

### 1. Core Ray Class (`src/Ray.h`)
- [ ] **`Ray::at(float t)`** - Calculate point along ray
  - Formula: `origin + t * direction`
  - Returns the 3D position at parameter `t`

### 2. Sphere Intersection (`src/Sphere.h`)
- [ ] **`Sphere::intersect()`** - Ray-sphere intersection test
  - Solve quadratic equation: `at² + bt + c = 0`
  - Calculate discriminant to determine if ray hits sphere
  - Return closest positive `t` value
  
- [ ] **`Sphere::normal_at()`** - Calculate surface normal
  - Formula: `normalize(point - center)`
  - Returns unit vector perpendicular to surface

### 3. Camera Ray Generation (`src/main.cpp`)
- [ ] **`Camera::get_ray(float u, float v)`** - Generate camera rays
  - Calculate point on image plane from (u, v) coordinates
  - Create ray from camera origin through that point

### 4. Ray Tracing Logic (`src/main.cpp`)
- [ ] **`trace_ray()`** - Main color function
  - Test ray against all spheres
  - Find closest intersection
  - Calculate surface normal at hit point
  - Convert normal to color for visualization
  - Return background color if no hit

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
