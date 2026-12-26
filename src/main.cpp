#include "config.h"
#include "obj_reader.h"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <stdexcept>

unsigned int make_shader(const std::string& vertex_path, const std::string& fragment_path);
unsigned int make_module(const std::string& path, unsigned int type);

int main(int argc, char** argv) {
    if (!glfwInit()) {
        std::cerr << "GLFW could not start\n";
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(800, 600, "OBJ viewer", nullptr, nullptr);
    if (!window) {
        std::cerr << "Could not create window\n";
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Could not load OpenGL\n";
        glfwTerminate();
        return 1;
    }

    std::vector<ObjVertex> vertices;
    unsigned int shader = 0;
    try {
        vertices = load_obj(argc > 1 ? argv[1] : PROJECT_ROOT "/assets/terrain.obj");
        shader = make_shader(PROJECT_ROOT "/src/shaders/vertex.vert",
                             PROJECT_ROOT "/src/shaders/fragment.frag");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        glfwTerminate();
        return 1;
    }

    Vec3 low = vertices[0].position, high = low;
    for (const auto& v : vertices) {
        low.x = std::min(low.x, v.position.x); high.x = std::max(high.x, v.position.x);
        low.y = std::min(low.y, v.position.y); high.y = std::max(high.y, v.position.y);
        low.z = std::min(low.z, v.position.z); high.z = std::max(high.z, v.position.z);
    }
    Vec3 center{(low.x+high.x)*0.5f, (low.y+high.y)*0.5f, (low.z+high.z)*0.5f};
    float radius = std::sqrt((high.x-center.x)*(high.x-center.x) +
                             (high.y-center.y)*(high.y-center.y) +
                             (high.z-center.z)*(high.z-center.z));
    float scale = radius > 0 ? 0.75f / radius : 1.0f;

    unsigned int vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(ObjVertex), vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ObjVertex), (void*)offsetof(ObjVertex, position));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ObjVertex), (void*)offsetof(ObjVertex, normal));
    glEnableVertexAttribArray(1);

    int center_loc = glGetUniformLocation(shader, "center");
    int scale_loc = glGetUniformLocation(shader, "scale");
    int angle_loc = glGetUniformLocation(shader, "angle");
    int aspect_loc = glGetUniformLocation(shader, "aspect");
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.06f, 0.08f, 0.12f, 1.0f);
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0) continue;
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shader);
        glUniform3f(center_loc, center.x, center.y, center.z);
        glUniform1f(scale_loc, scale * std::min(1.0f, (float)width / height));
        glUniform1f(angle_loc, (float)glfwGetTime() * 0.5f);
        glUniform1f(aspect_loc, (float)width / height);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<int>(vertices.size()));
        glfwSwapBuffers(window);
    }
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(shader);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

unsigned int make_module(const std::string& path, unsigned int type) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open shader: " + path);
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source = buffer.str();
    const char* text = source.c_str();
    unsigned int module = glCreateShader(type);
    glShaderSource(module, 1, &text, nullptr);
    glCompileShader(module);
    int success;
    glGetShaderiv(module, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[2048]{};
        glGetShaderInfoLog(module, sizeof(log), nullptr, log);
        glDeleteShader(module);
        throw std::runtime_error(path + ": " + log);
    }
    return module;
}

unsigned int make_shader(const std::string& vertex_path, const std::string& fragment_path) {
    unsigned int vertex = make_module(vertex_path, GL_VERTEX_SHADER);
    unsigned int fragment;
    try {
        fragment = make_module(fragment_path, GL_FRAGMENT_SHADER);
    } catch (...) {
        glDeleteShader(vertex);
        throw;
    }
    unsigned int program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[2048]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);
        throw std::runtime_error(std::string("Shader linking failed: ") + log);
    }
    return program;
}
