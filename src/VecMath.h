#pragma once

#include <cmath>

struct Vec3
{
    float x{};
    float y{};
    float z{};
};

struct Vec4
{
    float x{};
    float y{};
    float z{};
    float w{};
};

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vec3 operator*(const Vec3& a, float s) { return { a.x * s, a.y * s, a.z * s }; }

inline float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

inline Vec3 Cross(const Vec3& a, const Vec3& b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline float Length(const Vec3& v) { return std::sqrt(Dot(v, v)); }

inline bool Finite(const Vec3& v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

inline bool Finite(const Vec4& v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && std::isfinite(v.w);
}

inline Vec3 Normalize(const Vec3& v)
{
    const float n = Length(v);
    if (!std::isfinite(n) || n < 1.0e-6f) {
        return {};
    }
    return v * (1.0f / n);
}

inline float AngleDeg(const Vec3& a, const Vec3& b)
{
    const float d = Dot(Normalize(a), Normalize(b));
    if (d <= -1.0f) {
        return 180.0f;
    }
    if (d >= 1.0f) {
        return 0.0f;
    }
    return std::acos(d) * 180.0f / 3.14159265358979323846f;
}
