# Ray Tracing Primitives Reference

This document contains detailed explanations of the geometric primitives implemented in the ray tracer.

## Table of Contents
- [Sphere](#sphere)
- [Plane](#plane)
- [Triangle](#triangle)
- [Box (AABB)](#box-aabb)
- [General Concepts](#general-concepts)

---

## Sphere

### Mathematical Definition
A sphere is the set of all points at distance r from center C:
- `||P - C|| = r`
- Or equivalently: `(P - C) · (P - C) = r²`

### Ray-Sphere Intersection

**Ray equation:** `P(t) = origin + t * direction`  
**Sphere equation:** `(P - C) · (P - C) = r²`

Substituting and rearranging gives a quadratic equation: `at² + 2bt + c = 0`

Where:
- `oc = ray.origin - center`
- `a = dot(ray.direction, ray.direction)`
- `b = dot(oc, ray.direction)`
- `c = dot(oc, oc) - radius²`
- `discriminant = b² - ac`

**Solution:**
- If `discriminant < 0`: no intersection
- If `discriminant >= 0`: 
  - `t = (-b ± sqrt(discriminant)) / a`
  - Try closer root first (-), then farther root (+)
  - Accept first t in range [t_min, t_max]

### Normal Calculation
`normal = (hit_point - center) / radius`

---

## Plane

### Mathematical Definition
All points P on a plane satisfy: `(P - P₀) · N = 0`
- Where P₀ is a point on the plane
- N is the normal vector
- Equivalent form: `N · P = d`, where `d = N · P₀`

### Ray-Plane Intersection

**Algorithm:**
```
denominator = dot(ray.direction, normal)
if abs(denominator) < epsilon:
    return false  // parallel

numerator = dot(ray.origin - point, normal)
t = -numerator / denominator

if t < t_min or t > t_max:
    return false

return true
```

**Special Cases:**
1. `denominator ≈ 0`: Ray is parallel to plane
2. `numerator = 0`: Ray origin is on the plane

### Common Uses
- Ground planes
- Walls and floors
- Clipping planes
- Simplified mirrors

---

## Triangle

### Möller-Trumbore Algorithm

This is one of the most efficient ray-triangle intersection algorithms. It computes intersection and barycentric coordinates simultaneously.

### Mathematical Foundation

Any point P on a triangle can be expressed using barycentric coordinates:
`P = (1 - u - v) * v0 + u * v1 + v * v2`

Where:
- u, v are barycentric coordinates
- `u >= 0, v >= 0, u + v <= 1` (inside triangle)

### Algorithm Steps

1. **Compute edges:**
   ```
   edge1 = v1 - v0
   edge2 = v2 - v0
   ```

2. **Compute determinant:**
   ```
   h = cross(ray.direction, edge2)
   a = dot(edge1, h)
   ```

3. **Check if parallel:**
   ```
   if abs(a) < epsilon: return false
   ```

4. **Compute u:**
   ```
   f = 1.0 / a
   s = ray.origin - v0
   u = f * dot(s, h)
   if u < 0 or u > 1: return false
   ```

5. **Compute v:**
   ```
   q = cross(s, edge1)
   v = f * dot(ray.direction, q)
   if v < 0 or u + v > 1: return false
   ```

6. **Compute t:**
   ```
   t = f * dot(edge2, q)
   if t < t_min or t > t_max: return false
   ```

### Barycentric Coordinates

**Properties:**
- At v0: (u=0, v=0, w=1)
- At v1: (u=1, v=0, w=0)
- At v2: (u=0, v=1, w=0)
- At center: (u=1/3, v=1/3, w=1/3)

**Uses:**
- Texture coordinate interpolation
- Vertex color interpolation
- Normal interpolation (smooth shading)
- Any per-vertex attribute interpolation

### Normal Calculation
```
edge1 = v1 - v0
edge2 = v2 - v0
normal = normalize(cross(edge1, edge2))
```

**Important:** Vertices should be in counter-clockwise order when viewed from front (right-hand rule).

---

## Box (AABB)

### Slab Method

An AABB can be viewed as the intersection of three slabs:
- **X slab:** space between planes `x = min_corner.x` and `x = max_corner.x`
- **Y slab:** space between planes `y = min_corner.y` and `y = max_corner.y`
- **Z slab:** space between planes `z = min_corner.z` and `z = max_corner.z`

A ray intersects the box if and only if it's inside all three slabs simultaneously.

### Algorithm

For each axis, compute entry and exit t values:
```
t_near = (min_corner - ray.origin) / ray.direction
t_far = (max_corner - ray.origin) / ray.direction
if t_near > t_far: swap(t_near, t_far)
```

Then:
```
t_enter = max(t_near_x, t_near_y, t_near_z)
t_exit = min(t_far_x, t_far_y, t_far_z)
```

**Intersection conditions:**
- If `t_enter > t_exit`: ray misses
- If `t_exit < t_min`: box is behind ray
- If `t_enter > t_max`: box is too far

### Special Case: Division by Zero

If `ray.direction.x ≈ 0`, the ray is parallel to the YZ plane:
- If `origin.x` is outside `[min_corner.x, max_corner.x]`: no intersection
- Otherwise: set `t_near_x = -infinity`, `t_far_x = +infinity`

### Face Normal Determination

Based on which axis gave `t_enter`:
- X axis: normal = `(±1, 0, 0)`
- Y axis: normal = `(0, ±1, 0)`
- Z axis: normal = `(0, 0, ±1)`

Sign depends on which bound (min or max) was hit.

### Why AABBs Are Useful

1. **Bounding Volume Hierarchies (BVH):**
   - Wrap complex objects in AABBs
   - Create tree structure
   - Test cheap box intersection before expensive object intersection
   - Reduces complexity from O(n) to O(log n)

2. **Spatial Partitioning:**
   - Divide scene into grid of boxes
   - Only test objects in boxes ray passes through

3. **Frustum Culling:**
   - Test if objects are visible to camera

4. **Simple Geometric Primitive:**
   - Rooms, buildings, Minecraft worlds
   - Collision detection

---

## General Concepts

### Front Face vs Back Face

**Why determine face?**
- Normals should always point against the ray for consistent shading
- Important for transparency and refraction (different behavior entering vs exiting)
- Enables backface culling optimization

**Determination:**
```cpp
front_face = dot(ray.direction, outward_normal) < 0
normal = front_face ? outward_normal : -outward_normal
```

### t_min and t_max Range

**Why needed?**
- `t_min > 0`: Avoid numerical precision issues (self-intersection)
- `t_max`: Early rejection optimization
- Typically: `t_min = 0.001`, `t_max = infinity`

### HitRecord Structure

Bundles all intersection information:
- `point`: 3D position where ray hit
- `normal`: Surface normal at hit point
- `t`: Distance along ray
- `front_face`: Did ray hit from outside?
- `material`: Material properties for shading

---

## Optimization Techniques

### For Triangles
- **Precompute edges** in constructor for static scenes
- **Backface culling:** Check sign of determinant
- **Spatial structures:** BVH, kd-tree for meshes

### For Boxes
- **Precompute inv_direction:** `1.0 / ray.direction` (avoid division in loop)
- **SIMD:** Process X, Y, Z simultaneously
- **Early exit:** Return as soon as `t_enter > t_exit`

### For Planes
- **Store d:** Precompute `d = normal · point`
- **Reuse calculations** for many rays against same plane

### For Spheres
- **Bounding boxes:** Test AABB before sphere
- **Spatial partitioning:** Group nearby spheres

---

## Advanced Topics to Explore

### Smooth Shading (Triangles)
- Store per-vertex normals instead of face normal
- Interpolate using barycentric coordinates
- Creates smooth appearance from flat triangles

### Texture Mapping (Triangles)
- Add UV coordinates to vertices
- Interpolate using barycentric coordinates
- Sample texture at interpolated UV

### Oriented Bounding Boxes (OBB)
- For rotated boxes
- Transform ray to box's local space
- Do AABB test in local space

### Constructive Solid Geometry (CSG)
- Union, intersection, subtraction of primitives
- Create complex shapes from simple ones

### Mesh Loading
- Parse OBJ, PLY, or STL files
- Create triangle soup
- Build BVH for fast intersection

### Rounded Boxes
- Box with spheres at corners
- Cylinders along edges
- Smoother appearance
