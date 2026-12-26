#version 330 core
in vec3 normal;
out vec4 screenColor;

void main() {
    float light = 0.25 + 0.75 * max(dot(normalize(normal), normalize(vec3(0.5, 0.8, 1.0))), 0.0);
    screenColor = vec4(vec3(0.3, 0.7, 0.95) * light, 1.0);
}
