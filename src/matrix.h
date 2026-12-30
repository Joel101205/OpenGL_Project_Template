#pragma once

#include <array>
#include <cmath>

// OpenGL expects column-major matrices when transpose is GL_FALSE.
struct Mat4 {
    std::array<float, 16> data;
};

inline Mat4 identity_matrix() {
    return {{{1, 0, 0, 0,
              0, 1, 0, 0,
              0, 0, 1, 0,
              0, 0, 0, 1}}};
}

inline Mat4 translation_matrix(float x, float y, float z) {
    Mat4 result = identity_matrix();
    result.data[12] = x;
    result.data[13] = y;
    result.data[14] = z;
    return result;
}

// standad OpenGL perspective projection matrix
inline Mat4 perspective_matrix(float vertical_fov_radians, float aspect,
                               float near_plane, float far_plane) {
    float f = 1.0f / std::tan(vertical_fov_radians * 0.5f);
    return {{{f / aspect, 0, 0, 0,
              0, f, 0, 0,
              0, 0, (far_plane + near_plane) / (near_plane - far_plane), -1,
              0, 0, (2 * far_plane * near_plane) / (near_plane - far_plane), 0}}};
}
