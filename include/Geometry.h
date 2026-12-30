// Geometry.h
//
// Minimal 3D integer vector / rotation-matrix primitives.
//
// DESIGN NOTE (read this first):
// Instead of hand-writing 6 tables of "which of the 54 stickers swaps with
// which" (the classic approach, and a classic source of off-by-one bugs),
// this project represents the cube as 20 small physical cubies living at
// integer coordinates (x, y, z) in {-1, 0, 1}^3 (the 8 corners have all three
// coordinates non-zero, the 12 edges have exactly one zero coordinate; the 6
// face centers are omitted because on a 3x3 they never move relative to each
// other and carry no solving information).
//
// A face turn is just a 90-degree rotation matrix applied to every cubie
// that currently sits in that face's layer. This mirrors how a *physical*
// cube works, so it is easy to reason about, and its correctness can be
// checked mechanically (apply a turn 4 times -> identity; a turn composed
// with its inverse -> identity) instead of by manually proof-reading a
// permutation table.

#pragma once
#include <array>

namespace rcs {

struct Vec3 {
    int x = 0, y = 0, z = 0;

    bool operator==(const Vec3& o) const { return x == o.x && y == o.y && z == o.z; }
    bool operator!=(const Vec3& o) const { return !(*this == o); }
};

// A 3x3 integer rotation matrix, stored row-major. Only ever holds the
// entries of a 90-degree-multiple rotation about a coordinate axis (or
// products of those), so every entry is always in {-1, 0, 1}.
struct Mat3 {
    std::array<std::array<int, 3>, 3> m{{{1,0,0},{0,1,0},{0,0,1}}};

    static Mat3 identity() { return Mat3{}; }

    Vec3 apply(const Vec3& v) const {
        return Vec3{
            m[0][0]*v.x + m[0][1]*v.y + m[0][2]*v.z,
            m[1][0]*v.x + m[1][1]*v.y + m[1][2]*v.z,
            m[2][0]*v.x + m[2][1]*v.y + m[2][2]*v.z
        };
    }

    // returns (this * other)
    Mat3 multiply(const Mat3& other) const {
        Mat3 r;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                int sum = 0;
                for (int k = 0; k < 3; ++k) sum += m[i][k] * other.m[k][j];
                r.m[i][j] = sum;
            }
        }
        return r;
    }

    bool operator==(const Mat3& o) const { return m == o.m; }
    bool operator!=(const Mat3& o) const { return !(*this == o); }
};

// Base 90-degree rotation generators about each coordinate axis.
// (These are standard right-hand-rule rotation matrices; which physical
// face we associate with "+" vs "-" is an arbitrary but *fixed* choice made
// in Cube.cpp. What matters for correctness is only that each is a genuine
// order-4 rotation and that CW/CCW for a face are exact inverses of each
// other -- both of which are verified by the automated tests.)
inline Mat3 rotX() { return Mat3{{{{1,0,0},{0,0,-1},{0,1,0}}}}; }
inline Mat3 rotY() { return Mat3{{{{0,0,1},{0,1,0},{-1,0,0}}}}; }
inline Mat3 rotZ() { return Mat3{{{{0,-1,0},{1,0,0},{0,0,1}}}}; }

inline Mat3 transpose(const Mat3& a) {
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[j][i];
    return r;
}
// For a pure rotation matrix, the inverse equals the transpose.
inline Mat3 inverseRot(const Mat3& a) { return transpose(a); }

} // namespace rcs
