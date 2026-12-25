#version 330

layout(location = 0) in vec3 aVertexPosition;
layout(location = 1) in vec3 aVertexNormal;
layout(location = 2) in vec2 aVertexTexCoords;

uniform mat4 uMVPMatrix;    
uniform mat4 uModelMatrix;  
uniform mat3 uNormalMatrix; 


out vec3 vWorldPosition;
out vec3 vWorldNormal;
out vec2 vTexCoords;

void main() {
    vWorldPosition = vec3(uModelMatrix * vec4(aVertexPosition, 1));
    vWorldNormal = uNormalMatrix * aVertexNormal;
    vTexCoords = aVertexTexCoords;
    gl_Position = uMVPMatrix * vec4(aVertexPosition, 1);
}