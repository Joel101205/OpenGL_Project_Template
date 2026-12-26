#pragma once

#include <string>
#include <vector>

struct Vec3 {
    float x, y, z;
};

struct ObjVertex {
    Vec3 position;
    Vec3 normal;
};

// Loads triangle vertices in draw order. Polygon faces are triangulated.
std::vector<ObjVertex> load_obj(const std::string& path);
