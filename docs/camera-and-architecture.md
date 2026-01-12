# Camera and Architecture Reference

## Camera System

### Look-At Camera Model

The camera is defined by:
- **Position** (look_from): Where the camera is located
- **Target** (look_at): Point the camera looks toward
- **Up vector** (vup): Defines camera rotation around view axis
- **Field of View** (vfov): Vertical viewing angle in degrees
- **Aspect Ratio**: Width / height ratio

### Camera Coordinate System

Three orthonormal basis vectors:
- **w**: Points from look_at toward look_from (backward)
- **u**: Points to the right
- **v**: Points upward

**Construction:**
```
w = normalize(look_from - look_at)
u = normalize(cross(vup, w))
v = cross(w, u)
```

### Viewport Calculation

The viewport is the virtual screen in 3D space:

```
theta = vfov * π / 180
h = tan(theta / 2)
viewport_height = 2.0 * h
viewport_width = aspect_ratio * viewport_height

horizontal = viewport_width * u
vertical = viewport_height * v

focal_length = 1.0
lower_left_corner = origin - horizontal/2 - vertical/2 - focal_length * w
```

### Ray Generation

For normalized screen coordinates (s, t) in [0, 1]:
```
point = lower_left_corner + s * horizontal + t * vertical
direction = point - origin
ray = Ray(origin, direction)
```

### Field of View Effects

**Narrow FOV (20-40°):**
- Telephoto lens effect
- Objects appear closer
- Less perspective distortion

**Medium FOV (50-70°):**
- Natural perspective
- Similar to human vision

**Wide FOV (90-120°):**
- Fish-eye effect
- More perspective distortion
- Wider view angle

### Camera Examples

**Default view:**
```cpp
Camera(
    vec3(0, 0, 0),      // Position
    vec3(0, 0, -1),     // Look at
    vec3(0, 1, 0),      // Up
    90.0f,              // FOV
    aspect_ratio
);
```

**Bird's eye:**
```cpp
Camera(
    vec3(0, 10, 0),     // High above
    vec3(0, 0, 0),      // Looking down
    vec3(0, 0, -1),     // -Z is "up"
    90.0f,
    aspect_ratio
);
```

**Angled view:**
```cpp
Camera(
    vec3(-2, 2, 1),     // Offset position
    vec3(0, 0, -1),     // Scene center
    vec3(0, 1, 0),      // Y is up
    60.0f,
    aspect_ratio
);
```

---

## Architecture Overview

### Design Patterns

**Polymorphism:**
- All geometric primitives inherit from `Hittable`
- Single `hit()` interface for all shapes
- Enables uniform handling in scene

**Composite Pattern:**
- `Scene` IS-A `Hittable`
- `Scene` HAS-A collection of `Hittable` objects
- Enables recursive scene composition

**Separation of Concerns:**
- Geometry (Sphere, Plane, etc.) separate from materials
- Materials handle light interaction
- Clean, extensible design

### Class Hierarchy

```
Hittable (abstract)
├── Sphere
├── Plane
├── Triangle
├── Box
└── Scene (composite)

Material (abstract)
├── Lambertian (diffuse)
├── Metal (reflective)
└── Dielectric (glass)
```

### HitRecord Structure

Bundles intersection data:
```cpp
struct HitRecord {
    vec3 point;              // Hit position
    vec3 normal;             // Surface normal
    float t;                 // Distance along ray
    bool front_face;         // Front or back face
    shared_ptr<Material> material;
    
    void set_face_normal(Ray, vec3 outward_normal);
};
```

### Scene Management

**Linear search** (current):
- O(n) complexity
- Fine for < 100 objects
- Simple to understand and implement

**Future: BVH** (Bounding Volume Hierarchy):
- O(log n) complexity
- Essential for 1000+ objects
- Tree of bounding boxes

### Smart Pointers

**Why `std::shared_ptr`?**
- Multiple objects can share same material
- Automatic memory management
- No manual delete needed
- Correct polymorphic deletion

**Usage:**
```cpp
auto red = make_shared<Lambertian>(vec3(1, 0, 0));
auto sphere1 = make_shared<Sphere>(center1, r1, red);
auto sphere2 = make_shared<Sphere>(center2, r2, red);
// Both spheres share the same material instance
```

---

## Coordinate System

**Right-handed coordinates:**
- **X-axis:** Right (+) / Left (-)
- **Y-axis:** Up (+) / Down (-)
- **Z-axis:** Toward viewer (+) / Into screen (-)

**View direction:** Typically -Z (into screen)

**Important for:**
- Camera orientation
- Normal calculations
- Cross product order

---

## Rendering Pipeline

1. **Setup:**
   - Create camera
   - Build scene (add objects)

2. **For each pixel:**
   - Calculate normalized coordinates (u, v)
   - Generate ray through pixel
   - Trace ray through scene

3. **Ray tracing:**
   - Test ray against all objects
   - Find closest intersection
   - Return color based on normal (Phase 1-2)
   - Later: Use material to scatter ray (Phase 3)

4. **Output:**
   - Convert color to RGB [0-255]
   - Write to framebuffer
   - Display on screen

---

## Next Phase Preview

### Phase 3: Materials & Lighting

**Recursive ray tracing:**
```cpp
vec3 trace_ray(Ray ray, Scene scene, int depth) {
    if (depth <= 0) return vec3(0);
    
    HitRecord rec;
    if (scene.hit(ray, 0.001, infinity, rec)) {
        Ray scattered;
        vec3 attenuation;
        if (rec.material->scatter(ray, rec, attenuation, scattered)) {
            return attenuation * trace_ray(scattered, scene, depth-1);
        }
        return vec3(0);  // Absorbed
    }
    
    return background_color(ray);
}
```

**Material implementations:**
- **Lambertian:** Random hemisphere scattering
- **Metal:** Mirror reflection + fuzz
- **Dielectric:** Refraction using Snell's law

### Phase 4: Image Quality

**Anti-aliasing:**
- Multiple samples per pixel
- Random jitter within pixel
- Average results

**Gamma correction:**
```cpp
color_out = sqrt(color_linear);  // Gamma 2.0
```

**Depth of field:**
- Lens simulation
- Aperture size
- Focal distance

---

## Common Mistakes

### Camera
- **Wrong cross product order:** Not commutative!
- **Not normalizing:** Basis must be unit vectors
- **Parallel vup and view:** Choose perpendicular vup
- **FOV in radians:** Convert degrees to radians

### Ray Tracing
- **Self-intersection:** Use t_min > 0 (typically 0.001)
- **Wrong normal direction:** Always point against ray
- **Not checking t range:** Validate [t_min, t_max]

### Scene
- **Not updating closest_so_far:** Progressive filtering needed
- **Wrong object order:** Shouldn't matter with correct algorithm

---

## Extensions to Consider

### Camera
- Depth of field (defocus blur)
- Motion blur
- Orthographic projection
- Camera animation

### Scene
- Object removal
- Named groups
- Bounding box calculation
- Scene serialization
- Level of detail (LOD)

### Rendering
- Progressive rendering
- Multithreading
- Tile-based rendering
- Adaptive sampling
