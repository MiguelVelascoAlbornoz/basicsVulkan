#version 450

layout (location=0) in  vec3 vertexLocalPos;
layout (location=1) in  vec3 normal;

layout (location=0) out vec3 fragNormal;
layout (location=1) out vec3 worldPos;

// Los includes se pueden dejar: si no se usan, no molestan.
#include "../glsl/CameraUBO.glsl"
#include "../glsl/ModelUBO.glsl"
#include "../glsl/utils.glsl"
void main() {
    fragNormal = normal;
    worldPos   = vertexLocalPos + vec3(0.0, 0.0, 3.0);   // delante de la cámara (mira a +Z)
    gl_Position = cameraUBO.viewProjectionMatrix * vec4(worldPos, 1.0);
}