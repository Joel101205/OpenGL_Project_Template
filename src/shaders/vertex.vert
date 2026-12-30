#version 330 core
layout (location=0) in vec3 vertexPosition;
layout (location=1) in vec3 vertexNormal;

uniform mat4 mMatrix;
uniform mat4 vMatrix;
uniform mat4 pMatrix;

out vec3 normal;

void main() {
    vec4 vertexCamSpace = vMatrix * mMatrix * vec4(vertexPosition, 1.0);
    gl_Position = pMatrix * vertexCamSpace;
  
    normal = mat3(vMatrix * mMatrix) * vertexNormal;
}
