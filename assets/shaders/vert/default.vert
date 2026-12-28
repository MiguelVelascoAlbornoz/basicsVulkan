#version 450

layout (location=0) in  vec3 vertexLocalPos;
layout (location=1) in  vec3 normal;

layout (location=0) out vec3 fragNormal;
layout (location=1) out vec3 worldPos;
layout (location =2) out struct View {
    vec3 pos;
    vec3 dit;
} view;
layout(std140, push_constant) uniform Push {
    mat4 modelMatrix;
} push;


// Los includes se pueden dejar: si no se usan, no molestan.
//#include "glsl/CameraUBO.glsl"
//#include "glsl/ModelUBO.glsl"
#include "glsl/utils.glsl"
void main() {
    vec4 world = push.modelMatrix * vec4(vertexLocalPos, 1.0);
    worldPos   = world.xyz;
    fragNormal = normalize(transpose(inverse(mat3(push.modelMatrix))) * normal);

    view.pos = vec3(10.0f,10.0f,12.0f);
    view.dit = normalize(vec3(0.0f)-vec3(10.0f,10.0f,12.0f));
    mat4 viewMatrix = lookAtRH(vec3(10.0, 10.0, 12.0), vec3(0.0), vec3(0.0, 1.0, 0.0));
    mat4 projMatrix = perspectiveVK(radians(60.0), 1.0, 0.01, 100.0);
    gl_Position = projMatrix * viewMatrix * world;
}