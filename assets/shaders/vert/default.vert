#version 450
#include "glsl/View.glsl"
#include "glsl/utils.glsl"

layout (location=0) in  vec3 vertexLocalPos;
layout (location=1) in  vec3 normal;

layout (location=0) out vec3 fragNormal;
layout (location=1) out vec3 worldPos;

layout(std140, push_constant) uniform Push {
    mat4 modelMatrix;
} push;

void main() {
    vec4 world = push.modelMatrix * vec4(vertexLocalPos, 1.0);
    worldPos   = world.xyz;
    fragNormal = normalize(transpose(inverse(mat3(push.modelMatrix))) * normal);

    gl_Position = view.viewProjectionMatrix* world;
}