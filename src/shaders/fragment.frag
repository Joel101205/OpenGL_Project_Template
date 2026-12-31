#version 330 core

in vec3 normal;
in vec2 textureCoordinates;
out vec4 screenColor;

uniform sampler2D material;

void main() {
    float light = 0.25 + 0.75 * max(dot(normalize(normal), normalize(vec3(0.5, 0.8, 1.0))), 0.0);
    screenColor = texture(material, textureCoordinates) * light;
}
