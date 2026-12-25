#version 330

layout(location = 0) in vec3 aVertexPosition;

uniform mat4 uViewProjMatrix;
out vec3 vDirection;

void main() {
    vDirection = aVertexPosition;
    gl_Position = uViewProjMatrix * vec4(aVertexPosition, 1);
}