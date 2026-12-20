// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <cmath>
#include <algorithm>

struct Vec2 { float x{}, y{}; };
struct Vec3 {
    float x{}, y{}, z{};
    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    float length() const { return std::sqrt(x * x + y * y + z * z); }
    float distance(const Vec3& o) const { return (*this - o).length(); }
};

struct Vec4 { float x{}, y{}, z{}, w{}; };

struct Matrix4x4 {
    float m[4][4]{};
};

inline bool world_to_screen(const Vec3& world, Vec2& screen, const Matrix4x4& view_proj, int width, int height) {
    Vec4 clip;
    clip.x = world.x * view_proj.m[0][0] + world.y * view_proj.m[0][1] + world.z * view_proj.m[0][2] + view_proj.m[0][3];
    clip.y = world.x * view_proj.m[1][0] + world.y * view_proj.m[1][1] + world.z * view_proj.m[1][2] + view_proj.m[1][3];
    clip.z = world.x * view_proj.m[2][0] + world.y * view_proj.m[2][1] + world.z * view_proj.m[2][2] + view_proj.m[2][3];
    clip.w = world.x * view_proj.m[3][0] + world.y * view_proj.m[3][1] + world.z * view_proj.m[3][2] + view_proj.m[3][3];

    if (clip.w < 0.1f) return false;
    Vec3 ndc{ clip.x / clip.w, clip.y / clip.w, clip.z / clip.w };
    screen.x = (width  / 2.0f) * (1.0f + ndc.x);
    screen.y = (height / 2.0f) * (1.0f - ndc.y);
    return true;
}