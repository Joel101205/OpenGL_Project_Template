#version 330 core
layout (location=0) in vec3 vertexPos;
layout (location=1) in vec3 vertexNormal;

uniform vec3 center;
uniform float scale;
uniform float angle;
uniform float aspect;

out vec3 normal;

void main() {
    float c = cos(angle);
    float s = sin(angle);
    mat3 rotation = mat3(c, 0.0, -s,
                         0.0, 1.0, 0.0,
                         s, 0.0, c);
    vec3 p = rotation * ((vertexPos - center) * scale);
    // Tilt the model so its top is visible.
    mat3 tilt = mat3(1.0, 0.0, 0.0,
                     0.0, 0.866, 0.5,
                     0.0, -0.5, 0.866);
    p = tilt * p;
    normal = tilt * rotation * vertexNormal;
    gl_Position = vec4(p.x / max(aspect, 0.001), p.y, p.z, 1.0);
}
