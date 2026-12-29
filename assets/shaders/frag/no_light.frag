#version 450
layout(location = 0) out vec4 outColor;

layout (location = 1) in vec3 worldPos;
layout (location = 0) in vec3 fragNormal;

#include "glsl/LightMath.glsl"
#include "glsl/View.glsl"

void main() {
    vec3 objectColor = vec3(1.0f,1.0f,1.0f);
    float emission[N_LAMBDA];
    float fog[N_LAMBDA];
    float distance = length(view.pos-worldPos);
    rgbToSpectrum(objectColor,emission);
    rgbToSpectrum(fogColor,fog);
    for (int i = 0; i < N_LAMBDA; ++i) {
        float lambda = LAMBDA_MIN + float(i) * LAMBDA_STEP;
        emission[i] = attenuation(emission[i],distance,lambda,fog[i]);
    } 
    outColor = vec4(spectrumToRgb(emission),1.0f);

}