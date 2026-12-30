#pragma once

#include "matrix.h"
#include "obj_reader.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

class OrbitCamera {
public:
    Vec3 target{0, 0, 0};
    float distance = 12.0f;
    float yaw = 0.0f;
    float pitch = 0.0f;

    Vec3 position() const {
        return {target.x + distance * std::cos(pitch) * std::sin(yaw),
                target.y + distance * std::sin(pitch),
                target.z + distance * std::cos(pitch) * std::cos(yaw)};
    }

    Mat4 view_matrix() const {
        Vec3 eye = position();
        Vec3 forward = normalize({target.x-eye.x, target.y-eye.y, target.z-eye.z});
        Vec3 right = normalize(cross(forward, {0, 1, 0}));
        Vec3 up = cross(right, forward);
        return {{{right.x, up.x, -forward.x, 0,
                  right.y, up.y, -forward.y, 0,
                  right.z, up.z, -forward.z, 0,
                  -dot(right, eye), -dot(up, eye), dot(forward, eye), 1}}};
    }

    void orbit(double dx, double dy) {
        yaw -= static_cast<float>(dx) * 0.005f;
        pitch = std::clamp(pitch + static_cast<float>(dy) * 0.005f, -1.55f, 1.55f);
    }

    void zoom(double scroll) {
        distance = std::clamp(distance * static_cast<float>(std::exp(-scroll * 0.12)), 0.2f, 80.0f);
    }

    // Move the target along the camera's right and up directions.
    void pan(double dx, double dy, int window_height) {
        if (window_height <= 0) return;
        Vec3 eye = position();
        Vec3 forward = normalize({target.x-eye.x, target.y-eye.y, target.z-eye.z});
        Vec3 right = normalize(cross(forward, {0, 1, 0}));
        Vec3 up = cross(right, forward);
        // Vertical FOV is 60 degrees in the renderer.
        float units_per_pixel = 2.0f * distance * std::tan(3.14159265358979323846f / 6.0f) / window_height;
        float x = -static_cast<float>(dx) * units_per_pixel;
        float y = static_cast<float>(dy) * units_per_pixel;
        target.x += right.x*x + up.x*y;
        target.y += right.y*x + up.y*y;
        target.z += right.z*x + up.z*y;
    }

private:
    static float dot(Vec3 a, Vec3 b) {
        return a.x*b.x + a.y*b.y + a.z*b.z;
    }
    static Vec3 cross(Vec3 a, Vec3 b) {
        return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
    }
    static Vec3 normalize(Vec3 v) {
        float length = std::sqrt(dot(v, v));
        return {v.x/length, v.y/length, v.z/length};
    }
};

struct CameraInput {
    OrbitCamera camera;
    double last_x = 0, last_y = 0;
};

inline void camera_mouse_button(GLFWwindow* window, int, int action, int) {
    if (action == GLFW_PRESS) {
        auto* input = static_cast<CameraInput*>(glfwGetWindowUserPointer(window));
        glfwGetCursorPos(window, &input->last_x, &input->last_y);
    }
}

inline void camera_cursor_position(GLFWwindow* window, double x, double y) {
    auto* input = static_cast<CameraInput*>(glfwGetWindowUserPointer(window));
    double dx = x - input->last_x, dy = y - input->last_y;
    input->last_x = x;
    input->last_y = y;
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
        input->camera.orbit(dx, dy);
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        input->camera.pan(dx, dy, height);
    }
}

inline void camera_scroll(GLFWwindow* window, double, double y) {
    auto* input = static_cast<CameraInput*>(glfwGetWindowUserPointer(window));
    input->camera.zoom(y);
}
