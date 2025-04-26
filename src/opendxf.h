//
// Created by Ember Lee on 4/23/25.
//

namespace opendxf {
    enum object_type {
        POINT,
        LINE,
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

        [[nodiscard]] vec2 proj(const vec2 & v) const {
            // Projecting v onto this (u)
            // u * ((u dot v)/(u dot u))
            return (*this)*(this->dot(v)/(this->dot(*this)));
        }

        [[nodiscard]] vec2 swap() const {
            return {y, x};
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
        vec2 pos_a;
        vec2 pos_b;
    };

    int run();
}