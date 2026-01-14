# Ray Tracer Troubleshooting Guide

Common issues and solutions when implementing your CPU ray tracer.

---

## Segmentation Faults / Crashes

### Problem: Program crashes immediately when rendering starts

**Symptom:**
```
Rendering 800x600 image...
Scanline 0 / 600
zsh: segmentation fault  ./MyExecutable
```

**Root Cause:**
Scene objects are created with `nullptr` materials, but [`trace_ray()`](../src/main.cpp) attempts to call `record.material->scatter()`, which dereferences a null pointer.

**Where it happens:**
In [`trace_ray()`](../src/main.cpp) at this line:
```cpp
if (record.material->scatter(ray, record, attenuation, scattered)) {
    // ^ Crashes here if material is nullptr
```

**Solution:**
Always create scene objects with valid material instances. Never use `nullptr` for materials.

**Bad - Causes crash:**
```cpp
Scene create_scene() {
    Scene scene;
    auto material = nullptr;  // ❌ DON'T DO THIS
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, material));
    return scene;
}
```

**Good - Works correctly:**
```cpp
Scene create_scene() {
    Scene scene;
    
    // ✅ Create actual material instances
    auto red_diffuse = std::make_shared<Lambertian>(glm::vec3(0.7f, 0.3f, 0.3f));
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.5f, 0.5f, 0.5f));
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, red_diffuse));
    scene.add(std::make_shared<Plane>(glm::vec3(0.0f, -0.5f, 0.0f), 
                                      glm::vec3(0.0f, 1.0f, 0.0f), 
                                      ground));
    return scene;
}
```

---

## Shadow Acne (Pockmarked Surfaces)

### Problem: Rendered surfaces appear covered in dark spots/noise

**Symptom:**
Surfaces look "pockmarked" with random dark speckles, especially visible on diffuse materials.

**Root Cause:**
**Shadow acne** - a classic ray tracing artifact caused by floating-point precision errors. When a scattered ray originates exactly at the hit point on a surface, numerical imprecision can cause the ray to incorrectly re-intersect with the same surface it just bounced from, creating self-shadowing artifacts.

**Why it happens:**
```cpp
// Ray scatters from hit point
scattered = Ray(record.point, scatter_direction);

// When trace_ray() is called recursively:
scene.hit(scattered, 0.001f, infinity, record)
// Even with t_min=0.001, floating-point errors can cause:
// - record.point might be slightly below/above the actual surface
// - The ray intersects its own surface at t ≈ 0.001-0.01
// - This creates false shadows (shadow acne)
```

**Visual comparison:**
```
Without fix (shadow acne):          With fix (smooth):
┌─────────────────┐                ┌─────────────────┐
│ ░░░░░░░░░░░░░░░ │                │                 │
│ ░░▓░░▓░░░▓░░░░░ │                │                 │
│ ░▓░░░░░▓░░░░▓░░ │                │     Smooth      │
│ ░░░▓░░░░░▓░░░░▓ │                │     Diffuse     │
│ ░░░░░▓░░░░░▓░░░ │                │     Surface     │
└─────────────────┘                └─────────────────┘
(dark speckles everywhere)         (no artifacts)
```

**Solution:**
Offset the ray origin slightly along the surface normal to ensure it starts above the surface.

**Implementation in [`Lambertian::scatter()`](../src/Material.h):**

Before (causes shadow acne):
```cpp
scattered = Ray(record.point, scatter_direction);  // ❌ Starts exactly on surface
```

After (fixes shadow acne):
```cpp
// Offset ray origin slightly along normal to prevent shadow acne
scattered = Ray(record.point + record.normal * 0.001f, scatter_direction);  // ✅
```

**Why this works:**
- `record.normal * 0.001f` creates a small offset (epsilon) away from the surface
- The scattered ray now starts in empty space, just above the surface
- Self-intersection is avoided while remaining visually imperceptible
- The offset value (0.001f) is small enough to be invisible but large enough to prevent precision errors

**Apply to all materials:**

For [`Metal::scatter()`](../src/Material.h):
```cpp
scattered = Ray(record.point + record.normal * 0.001f, 
                reflected + fuzz * random_unit_vector());
```

For [`Dielectric::scatter()`](../src/Material.h):
```cpp
scattered = Ray(record.point + record.normal * 0.001f, direction);
```

**Alternative solutions:**
1. **Increase t_min**: Use larger minimum intersection distance (e.g., `0.01f` instead of `0.001f`)
   - Less precise, may miss very close intersections
2. **Adaptive epsilon**: Scale offset based on distance from camera
   - More complex, usually unnecessary for basic ray tracers

---

## Grainy / Noisy Rendering (Monte Carlo Noise)

### Problem: Image looks grainy with random speckles everywhere

**Symptom:**
The entire rendered image has a grainy, TV-static-like appearance. Objects are visible but covered in multicolored noise/grain.

**Visual example:**
```
Grainy (1 sample/pixel):          Smooth (10 samples/pixel):
┌─────────────────┐              ┌─────────────────┐
│ ▓░▒▓░▒░▓▒░▓░▒▓░ │              │                 │
│ ░▓▒░▓▒▓░▒▓░▒░▓▒ │              │                 │
│ ▒░▓░▒▓░▒░▓▒▓░▒░ │              │   Clean, Smooth │
│ ▓▒░▓░▒▓▒░▓░▒▓░▒ │              │   Rendering     │
│ ░▓▒▓░▒░▓▒░▓▒░▓▒ │              │                 │
└─────────────────┘              └─────────────────┘
(every pixel is noisy)           (averaged samples)
```

**Root Cause:**
This is **Monte Carlo noise**, NOT shadow acne (which appears as dark spots only). Path tracers use random sampling - casting one random ray per pixel gives statistically correct but noisy results. You need multiple samples per pixel averaged together to reduce this variance.

**Why it happens:**
```cpp
// Single ray per pixel - noisy!
Ray ray = camera.get_ray(u, v);
glm::vec3 color = trace_ray(ray, scene, MAX_DEPTH);
set_pixel(surface, i, j, color);  // ❌ Very noisy with random scattering
```

Each pixel gets ONE random ray with random Lambertian scattering. Different pixels get different random bounces, creating grain.

**Solution: Anti-Aliasing with Multi-Sampling**

Implement **supersampling** - cast multiple rays per pixel with random offsets and average the results:

**Step 1: Add samples configuration**
```cpp
// In main.cpp configuration section:
const int SAMPLES_PER_PIXEL = 10;  // More samples = smoother but slower
```

**Step 2: Update render loop**
```cpp
void render(SDL_Surface* surface, const Camera& camera, const Scene& scene) {
    std::cout << "Using " << SAMPLES_PER_PIXEL << " samples per pixel\n";
    
    SDL_LockSurface(surface);
    
    for (int j = 0; j < SCREEN_HEIGHT; ++j) {
        for (int i = 0; i < SCREEN_WIDTH; ++i) {
            glm::vec3 pixel_color(0.0f, 0.0f, 0.0f);
            
            // Cast multiple rays per pixel
            for (int s = 0; s < SAMPLES_PER_PIXEL; ++s) {
                // Random offset within pixel
                float random_u = static_cast<float>(rand()) / RAND_MAX;
                float random_v = static_cast<float>(rand()) / RAND_MAX;
                
                float u = (static_cast<float>(i) + random_u) / (SCREEN_WIDTH - 1);
                float v = (static_cast<float>(SCREEN_HEIGHT - 1 - j) + random_v) / (SCREEN_HEIGHT - 1);
                
                Ray ray = camera.get_ray(u, v);
                pixel_color += trace_ray(ray, scene, MAX_DEPTH);  // Accumulate
            }
            
            // Average all samples
            pixel_color /= static_cast<float>(SAMPLES_PER_PIXEL);
            
            set_pixel(surface, i, j, pixel_color);
        }
    }
    
    SDL_UnlockSurface(surface);
}
```

**Understanding the Math:**

Monte Carlo integration estimates an integral (in this case, the rendering equation) by taking random samples and averaging:

```
True Color ≈ (Sample₁ + Sample₂ + ... + Sampleₙ) / n
```

- **1 sample**: High variance (very noisy)
- **10 samples**: Good balance for testing
- **100 samples**: Very smooth, professional quality
- **1000+ samples**: Production quality, very slow

**Important: Initialize Random Seed**

Make sure to initialize the random number generator, or you'll get the same "random" pattern every time:

```cpp
// At start of main():
srand(static_cast<unsigned>(time(nullptr)));
```

Or in the random function itself (Material.h):
```cpp
float random_float() {
    static bool initialized = false;
    if (!initialized) {
        srand(static_cast<unsigned>(time(nullptr)));
        initialized = true;
    }
    return static_cast<float>(rand()) / RAND_MAX;
}
```

**Performance Trade-offs:**

| Samples | Quality | Relative Speed |
|---------|---------|----------------|
| 1 | Very noisy | 1x (baseline) |
| 4 | Still grainy | 4x slower |
| 10 | Acceptable | 10x slower |
| 50 | Smooth | 50x slower |
| 100 | Very smooth | 100x slower |
| 500+ | Production | 500x+ slower |

**Recommendations:**
- **Development/Testing**: 1-4 samples (fast iterations)
- **Preview**: 10-20 samples (good quality, reasonable speed)
- **Final Render**: 50-100+ samples (high quality)

**Shadow Acne vs Monte Carlo Noise - Key Differences:**

| Aspect | Shadow Acne | Monte Carlo Noise |
|--------|-------------|-------------------|
| **Appearance** | Dark spots/speckles on surfaces | Grain everywhere, all colors |
| **Location** | Only on surfaces | Entire image |
| **Cause** | Self-intersection (FP precision) | Insufficient sampling |
| **Fix** | Offset ray origin | More samples per pixel |
| **Cost** | Free (just add offset) | Proportional to sample count |

Both can appear together! Fix shadow acne first (it's free), then add anti-aliasing.

---

## No Lighting / Everything Black

### Problem: Scene renders but everything appears black

**Possible Causes:**

**1. MAX_DEPTH is too low:**
```cpp
const int MAX_DEPTH = 0;  // ❌ No bounces allowed, everything black
```
Solution: Use `MAX_DEPTH = 5` or higher for realistic lighting.

**2. Materials not scattering:**
Check that material `scatter()` methods return `true` and set proper `attenuation`.

**3. All materials are absorbing:**
```cpp
// This absorbs all light:
virtual bool scatter(...) const override {
    return false;  // ❌ Absorbs all rays
}
```

---

## Extremely Bright / Washed Out Images

### Problem: Everything appears white or overly bright

**Cause:**
Colors exceeding [0,1] range before clamping, or attenuation values > 1.0.

**Solution:**
Ensure material albedo values are in [0,1] range:
```cpp
// ❌ BAD - values > 1.0
auto too_bright = std::make_shared<Lambertian>(glm::vec3(2.0f, 1.5f, 1.8f));

// ✅ GOOD - values in [0,1]
auto correct = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.6f, 0.7f));
```

---

## Performance Issues

### Problem: Rendering takes extremely long

**Common causes:**

**1. MAX_DEPTH too high:**
```cpp
const int MAX_DEPTH = 1000;  // ❌ Excessive bounces, very slow
```
Solution: Use 5-50 depending on scene complexity.

**2. Random number generation:**
Using slow RNG. Prefer:
```cpp
// ✅ Fast
static std::mt19937 gen(std::random_device{}());
static std::uniform_real_distribution<float> dis(0.0f, 1.0f);
return dis(gen);
```

**3. Debug build:**
Always build in Release mode for final renders:
```bash
cmake -DCMAKE_BUILD_TYPE=Release ..
```

---

## Object Not Appearing in Scene

### Problem: Added object to scene but can't see it

**Debugging checklist:**

1. **Is it in front of the camera?**
   - Check object position vs [`Camera`](../src/Camera.h) position and look-at point
   
2. **Is it within the view frustum?**
   - Object might be outside camera's field of view
   
3. **Does it have a material?**
   - Objects without materials will crash (see segfault section above)
   
4. **Is it too small/large?**
   - Check radius for spheres, bounds for boxes
   
5. **Is it being occluded?**
   - Another object might be blocking it

**Debug technique:**
Temporarily create a simple test scene with just the problematic object:
```cpp
Scene debug_scene() {
    Scene scene;
    auto mat = std::make_shared<Lambertian>(glm::vec3(1.0f, 0.0f, 0.0f));
    
    // Just the one object you're debugging
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, mat));
    
    return scene;
}
```

---

## Tips for Clean Rendering

1. **Always initialize materials properly** - never use `nullptr`
2. **Always offset scattered rays** - prevents shadow acne
3. **Reasonable MAX_DEPTH** - 5-10 for testing, 20-50 for final renders
4. **Material albedo in [0,1]** - prevents color overflow
5. **Build in Release mode** - significant performance improvement
6. **Start simple** - test with basic scenes before complex ones

---

## Quick Diagnostic

If you're not sure what's wrong:

```cpp
// Minimal test scene - if this works, problem is in your scene setup
Scene diagnostic_scene() {
    Scene scene;
    auto red = std::make_shared<Lambertian>(glm::vec3(0.8f, 0.2f, 0.2f));
    auto ground = std::make_shared<Lambertian>(glm::vec3(0.5f, 0.5f, 0.5f));
    
    scene.add(std::make_shared<Sphere>(glm::vec3(0.0f, 0.0f, -3.0f), 0.5f, red));
    scene.add(std::make_shared<Plane>(glm::vec3(0.0f, -0.5f, 0.0f), 
                                      glm::vec3(0.0f, 1.0f, 0.0f), 
                                      ground));
    return scene;
}
```

If this minimal scene works but your complex scene doesn't, the problem is in how you're setting up your scene objects.
