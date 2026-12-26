#version 450

layout (location=0) in  vec3 vertexLocalPos;
layout (location=1) in  vec3 normal;

layout (location=0) out vec3 fragNormal;
layout (location=1) out vec3 worldPos;



// Los includes se pueden dejar: si no se usan, no molestan.
//#include "glsl/CameraUBO.glsl"
//#include "glsl/ModelUBO.glsl"
#include "glsl/utils.glsl"
void main() {
    fragNormal = normal;
    worldPos   = vertexLocalPos;   // delante de la cámara (mira a +Z)
    fragNormal = normal;//
    mat4 viewMatrix =lookAtRH(vec3(10.0f,10.0f,12.0f), vec3(0.0f,0.0f,0.0f), vec3(0.0f,1.0f,0.0f));
    mat4 projMatrix = perspectiveVK(120, 1, 0.01, 100);
    gl_Position =projMatrix*viewMatrix*vec4(worldPos,1.0f);//cameraUBO.viewProjectionMatrix * vec4(worldPos, 1.0);
}