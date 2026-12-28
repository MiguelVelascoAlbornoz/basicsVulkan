#version 450
#include "glsl/random.glsl"
layout(location = 0) out vec4 outColor;

layout (location = 1) in vec3 worldPos;
layout (location = 0) in vec3 fragNormal;

//layout(binding = 1) uniform sampler2D image;

//#include "glsl/CameraUBO.glsl"


void main() {
    outColor = vec4(vec3(0,0,0),1.0f);

}