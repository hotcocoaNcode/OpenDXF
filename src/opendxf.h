//
// Created by Ember Lee on 4/23/25.
//

#pragma once

// I know this is bad and highly avoidable,
// but would you rather me return a void* and size_t?
// I'd rather me not return a void* and size_t.
#include <vector>
#include <string>

namespace opendxf {
    enum object_type {
        LINE,
        POINT,
        POLYLINE,
        CIRCLE,
        ARC,
        ELLIPSE,
        OBJECT_TYPE_MAX_VALUE
    };

    struct vec2 {
        float x;
        float y;

        vec2 operator+(const vec2 & b) const {
            return {x + b.x, y + b.y};
        }

        vec2 operator-(const vec2 & b) const {
            return {x - b.x, y - b.y};
        }

        vec2 operator*(const vec2 & b) const {
            return {x * b.x, y * b.y};
        }

        vec2 operator/(const vec2 & b) const {
            return {x / b.x, y / b.y};
        }

        vec2 operator+(const float & b) const {
            return {x + b, y + b};
        }

        vec2 operator-(const float & b) const {
            return {x - b, y - b};
        }

        vec2 operator*(const float & b) const {
            return {x * b, y * b};
        }

        vec2 operator/(const float & b) const {
            return {x / b, y / b};
        }

        [[nodiscard]] float dot(const vec2 & v) const {
            return x * v.x + y * v.y;
        }

        [[nodiscard]] float sum() const {
            return x + y;
        }

        [[nodiscard]] vec2 normalized() const {
            const float c = x + y;
            return {x / c, y / c};
        }

        [[nodiscard]] vec2 proj(const vec2 & v) const {
            // Projecting v onto this (u)
            // u * ((u dot v)/(u dot u))
            return (*this)*(this->dot(v)/(this->dot(*this)));
        }

        [[nodiscard]] vec2 swap() const {
            return {y, x};
        }

        [[nodiscard]] float sqdist(const vec2 & v) const {
            const float a = this->x - v.x;
            const float b = this->y - v.y;
            return a*a + b*b;
        }

        [[nodiscard]] float length() const {
            return sqrtf(x * x + y * y);
        }
    };

    struct vec3 {
        union {
            float x;
            float r;
        };
        union {
            float y;
            float g;
        };
        union {
            float z;
            float b;
        };
    };

    struct object {
        object_type type;
        std::vector<vec2> vertices;
    };

    int run();
    std::string& get_current_file_name();
    std::vector<object>& get_document();
    void save_state();
    void undo();
    void redo();
    void quantize_all();
    void purge_dead_geometry();
}
