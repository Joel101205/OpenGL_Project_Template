#pragma once

#include <string>
#include <vector>

struct Vec3 {
    float x, y, z;
};

struct Vec2 {
    float x, y;
};

struct ObjVertex {
    Vec3 position;
    Vec3 normal;
    Vec2 texture;
};

// Loads triangle vertices in draw order. Polygon faces are triangulated.
std::vector<ObjVertex> load_obj(const std::string& path);
