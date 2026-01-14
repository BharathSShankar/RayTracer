# Ray Tracer Documentation

This directory contains comprehensive documentation for the ray tracer project.

## 📚 Documentation Files

### [next-steps.md](next-steps.md)
**Your primary roadmap for Phases 3-5**
- Complete checklist of remaining features
- Phase 3: Materials and Lighting
- Phase 4: Image Quality (anti-aliasing, gamma correction)
- Phase 5: Optimization (multithreading, BVH)
- Learning resources and tips

### [troubleshooting.md](troubleshooting.md) ⚠️
**Common issues and solutions**
- Segmentation faults and crashes
- Shadow acne (pockmarked surfaces)
- Lighting problems
- Performance issues
- Quick diagnostics and debugging tips

### [primitives-reference.md](primitives-reference.md)
**Deep dive into geometric primitives**
- Sphere intersection (quadratic equation)
- Plane intersection (dot product method)
- Triangle intersection (Möller-Trumbore algorithm)
- Box intersection (slab method)
- Mathematical derivations and algorithms
- Optimization techniques
- Advanced topics

### [camera-and-architecture.md](camera-and-architecture.md)
**Camera system and project architecture**
- Look-at camera model
- Field of view calculations
- Coordinate systems
- Design patterns used
- Polymorphism and smart pointers
- Rendering pipeline
- Common mistakes and solutions

### [phase-1-2-guide.md](phase-1-2-guide.md)
**Original implementation guide**
- Phase 1 & 2 task breakdown
- Learning objectives
- Debugging tips
- Concept explanations

## 🚀 Quick Start

1. **Completed:** Phases 1 & 2 (basic geometry and primitives)
2. **Next:** Start with [next-steps.md](next-steps.md) → Phase 3
3. **Reference:** Use other docs when you need detailed explanations

## 📖 How to Use This Documentation

**When implementing features:**
- Check [next-steps.md](next-steps.md) for what to do next
- Reference specific primitive docs in [primitives-reference.md](primitives-reference.md)
- Consult [camera-and-architecture.md](camera-and-architecture.md) for design questions

**When debugging:**
- Review algorithm details in [primitives-reference.md](primitives-reference.md)
- Check common mistakes in [camera-and-architecture.md](camera-and-architecture.md)
- Follow debugging tips in [phase-1-2-guide.md](phase-1-2-guide.md)

**When learning:**
- Read mathematical derivations in [primitives-reference.md](primitives-reference.md)
- Study design patterns in [camera-and-architecture.md](camera-and-architecture.md)
- Follow learning resources in [next-steps.md](next-steps.md)

## 🎯 Current Status

**✅ Completed:**
- All Phase 1 tasks (basic geometry)
- All Phase 2 tasks (more primitives)
- Clean, focused code (verbose comments moved to docs)
- Multiple scene compositions for testing

**🔜 Next Up:**
- Phase 3: Materials (Lambertian, Metal, Dielectric)
- Recursive ray tracing
- Realistic lighting

## 💡 Tips

- Code files are now concise - check docs/ for detailed explanations
- Always test with simple scenes first
- Use next-steps.md as your checklist
- Don't hesitate to reference the math when stuck

Happy ray tracing! 🌟
