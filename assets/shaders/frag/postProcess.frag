

#version 450
layout(set= 1,binding = 0) uniform sampler2D sceneColor;
layout(set= 1,binding = 1) uniform sampler2D sceneDepth;
//layout(binding = 1) uniform sampler2D sceneDepth;
vec4 sampleTexture(vec2 uv, sampler2D samp){
    return texture(samp,uv);
}

#include "glsl/generalPostProcessFrag.glsl"

