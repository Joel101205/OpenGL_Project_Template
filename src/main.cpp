#include "config.h"

#include <cstddef>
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
    Material* material;

    try {
        vertices = load_obj(argc > 1 ? argv[1] : PROJECT_ROOT "/assets/terrain.obj");
        shader = make_shader(PROJECT_ROOT "/src/shaders/vertex.vert",
                             PROJECT_ROOT "/src/shaders/fragment.frag");
        material = new Material("../assets/ground.jpg");

    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        glfwTerminate();
        return 1;
    }

    // vertex array object, vertex buffer object
    unsigned int vao, vbo;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(ObjVertex), vertices.data(), GL_STATIC_DRAW);
  
    //vertex position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(ObjVertex), (void*)offsetof(ObjVertex, position));
    glEnableVertexAttribArray(0);
    
    //vertex normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ObjVertex), (void*)offsetof(ObjVertex, normal));
    glEnableVertexAttribArray(1);

    // vertex texture coordinates
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(ObjVertex), (void*)offsetof(ObjVertex, texture));
    glEnableVertexAttribArray(2);

    int mMatrix_loc = glGetUniformLocation(shader, "mMatrix");
    int vMatrix_loc = glGetUniformLocation(shader, "vMatrix");
    int pMatrix_loc = glGetUniformLocation(shader, "pMatrix");
    
    if (mMatrix_loc < 0 || vMatrix_loc < 0 || pMatrix_loc < 0) {
        std::cerr << "A matrix uniform was not found in the shader\n";
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &vbo);
        glDeleteProgram(shader);
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }

    // The model remains at the world origin. Mouse input changes the camera.
    const Mat4 model = identity_matrix();
    CameraInput camera_input;

    glfwSetWindowUserPointer(window, &camera_input);
    glfwSetMouseButtonCallback(window, camera_mouse_button);
    glfwSetCursorPosCallback(window, camera_cursor_position);
    glfwSetScrollCallback(window, camera_scroll);
    glfwGetCursorPos(window, &camera_input.last_x, &camera_input.last_y);

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.06f, 0.08f, 0.12f, 1.0f);

    // set texture units
    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader, "material"), 0);


    //enable alpha blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width <= 0 || height <= 0) continue;

        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shader);
        
        const float aspect = static_cast<float>(width) / height;
        const Mat4 projection = perspective_matrix(60.0f * 3.14159265358979323846f / 180.0f,
                                                    aspect, 0.1f, 100.0f);
        const Mat4 view = camera_input.camera.view_matrix();
        
        glUniformMatrix4fv(mMatrix_loc, 1, GL_FALSE, model.data.data());
        glUniformMatrix4fv(vMatrix_loc, 1, GL_FALSE, view.data.data());
        glUniformMatrix4fv(pMatrix_loc, 1, GL_FALSE, projection.data.data());

        material->use(0);

        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<int>(vertices.size()));
        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(shader);
    delete material;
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