#pragma once

#include <glm/glm.hpp>

/**
 * @brief Ray class - parametric line representation P(t) = origin + t * direction
 */
class Ray {
public:
    glm::vec3 origin;
    glm::vec3 direction;

    Ray() : origin(0.0f, 0.0f, 0.0f), direction(1.0f, 0.0f, 0.0f) {}
    
    Ray(const glm::vec3& origin, const glm::vec3& direction) 
        : origin(origin), direction(direction) {}

    /**
     * @brief Evaluate ray at parameter t
     * @return Point along ray at distance t
     */
    glm::vec3 at(float t) const {
        return origin + t * direction;
    }
};
