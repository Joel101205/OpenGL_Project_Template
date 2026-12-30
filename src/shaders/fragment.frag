#version 330 core

in vec3 normal;
in vec2 textureCoordinates;
out vec4 screenColor;

void main() {
    float light = 0.25 + 0.75 * max(dot(normalize(normal), normalize(vec3(0.5, 0.8, 1.0))), 0.0);
    screenColor = vec4(vec3(1.0) * light, 1.0);
}
