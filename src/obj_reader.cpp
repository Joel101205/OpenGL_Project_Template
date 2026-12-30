#include "obj_reader.h"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
Vec3 face_normal(Vec3 a, Vec3 b, Vec3 c) {
    Vec3 u{b.x-a.x, b.y-a.y, b.z-a.z};
    Vec3 v{c.x-a.x, c.y-a.y, c.z-a.z};
    Vec3 n{u.y*v.z-u.z*v.y, u.z*v.x-u.x*v.z, u.x*v.y-u.y*v.x};
    float length = std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    if (length == 0) return {0, 0, 1};
    return {n.x/length, n.y/length, n.z/length};
}

std::size_t obj_index(const std::string& text, std::size_t count) {
    std::size_t used = 0;
    int index = std::stoi(text, &used);
    if (used != text.size() || index == 0) throw std::runtime_error("invalid index");
    long long resolved = index > 0 ? static_cast<long long>(index)-1
                                  : static_cast<long long>(count)+index;
    if (resolved < 0 || resolved >= static_cast<long long>(count))
        throw std::runtime_error("index out of range");
    return static_cast<std::size_t>(resolved);
}

// stores the indices of the attributes for each vertex
struct Corner {
    std::size_t position;
    int normal;
    int texture;
};
}

std::vector<ObjVertex> load_obj(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open OBJ: " + path);

    std::vector<Vec3> positions, normals;
    std::vector<Vec2> textures;
    std::vector<ObjVertex> vertices;
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(file, line)) {
        ++line_number;

        line = line.substr(0, line.find('#'));
        std::istringstream input(line);
        std::string kind;
        input >> kind;

        try {
            // vertex of normal
            if (kind == "v" || kind == "vn") {
                Vec3 value{};
                if (!(input >> value.x >> value.y >> value.z))
                    throw std::runtime_error("expected three coordinates");
                (kind == "v" ? positions : normals).push_back(value);
            }

            // texture coordinates
            else if (kind == "vt") {
                Vec2 value{};
                if (!(input >> value.x >> value.y)) {
                    throw std::runtime_error("expected two coordinates");
                }
                textures.push_back(value);
            }
            
            else if (kind == "f") {
                std::vector<Corner> face;
                std::string token;

                while (input >> token) {
                    auto first = token.find('/');

                    auto second = (first == std::string::npos) ? std::string::npos : token.find('/', first + 1);

                    Corner corner{
                        obj_index(token.substr(0, first), positions.size()),
                        -1,
                        -1
                    };

                    // Texture index
                    if (first != std::string::npos) {
                        std::string texture_index = token.substr(
                            first + 1,
                            second == std::string::npos
                                ? std::string::npos
                                : second - first - 1
                        );

                        if (!texture_index.empty()) {
                            corner.texture = static_cast<int>(
                                obj_index(texture_index, textures.size())
                            );
                        }
                    }

                    // Normal index
                    if (second != std::string::npos && second + 1 < token.size()) {
                        corner.normal = static_cast<int>(
                            obj_index(token.substr(second + 1), normals.size()));
                    }

                    face.push_back(corner);
                }
                if (face.size() < 3) throw std::runtime_error("face needs at least three vertices");

                for (std::size_t i = 1; i+1 < face.size(); ++i) {
                    Corner triangle[]{face[0], face[i], face[i+1]};

                    Vec3 normal = face_normal(positions[triangle[0].position],
                                              positions[triangle[1].position],
                                              positions[triangle[2].position]);
                                              
                    for (auto corner : triangle) {
                        Vec2 texture = (corner.texture >= 0) ? textures[corner.texture] : Vec2{0.0, 0.0};

                        vertices.push_back({positions[corner.position],
                            corner.normal < 0 ? normal : normals[corner.normal], 
                            texture});
                        }
                }
            }
        } catch (const std::exception& e) {
            throw std::runtime_error(path + ":" + std::to_string(line_number) + ": " + e.what());
        }
    }
    if (vertices.empty()) throw std::runtime_error("OBJ has no faces: " + path);
    return vertices;
}
