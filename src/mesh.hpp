#pragma once
#include <cmath>
#include <string>
#include <vector>

namespace fold {
constexpr float pi = 3.14159265f;
struct Vec {
    float x, y, z;
    Vec operator+(Vec other) const { return {x+other.x, y+other.y, z+other.z}; }
    Vec operator-(Vec other) const { return {x-other.x, y-other.y, z-other.z}; }
    Vec operator*(float scale) const { return {x*scale, y*scale, z*scale}; }
};
inline Vec normal(Vec first, Vec second) {
    Vec cross{first.y*second.z-first.z*second.y, first.z*second.x-first.x*second.z,
              first.x*second.y-first.y*second.x};
    float length = std::sqrt(cross.x*cross.x + cross.y*cross.y + cross.z*cross.z);
    return length > 0.000001f ? cross*(1/length) : Vec{0,1,0};
}

struct Triangle { Vec first, second, third; };
using Mesh = std::vector<Triangle>;
Mesh cube();
Mesh lathe(int sides, float bottom, float top);
Mesh sphere(int slices, int rings);
Mesh crystal(int sides);
Mesh readObj(const std::string& path);
void writeObj(const Mesh& mesh, const std::string& path);
}
