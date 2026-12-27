#version 450
#include "glsl/random.glsl"
layout(location = 0) out vec4 outColor;

layout (location = 1) in vec3 worldPos;
layout (location = 0) in vec3 fragNormal;

//layout(binding = 1) uniform sampler2D image;

//#include "glsl/CameraUBO.glsl"
layout (std140,binding = 0) uniform Col {
    float r,g,b;
} col;

void main() {
    outColor = vec4(vec3(col.r,col.g,col.b),1.0f);

}