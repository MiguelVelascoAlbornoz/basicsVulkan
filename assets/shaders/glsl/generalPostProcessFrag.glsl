layout(location = 0) in vec2 uv;      // coordenadas UV interpoladas desde el vertex shader
layout(location = 0) out vec4 outColor;

#include "random.glsl"
#include "glsl/LightMath.glsl"
#include "glsl/View.glsl"

void main() {
    float d = sampleTexture(uv, sceneDepth).r;

    vec3 fwd   = normalize(-view.direction);
    vec3 right = normalize(cross(fwd, vec3(0.0, 1.0, 0.0)));
    vec3 up    = cross(right, fwd);
    vec2 ndc   = (uv * 2.0 - 1.0) * TAN_HALF;
    vec3 ray   = fwd + right * ndc.x - up * ndc.y;   // Y invertida en Vulkan

    float maxDist = 1e6;                             // background: "infinito"
    if (d < 1.0) {
        float z = 0.01 * 100.0 / (100.0 - d * (100.0 - 0.01));
        maxDist = z * length(ray);
    }

    float L = halo(view.pos, normalize(ray), maxDist, lights[0].pos) * HALO_INTENSITY;

    // La escena está en sRGB: hay que sumar la luz en lineal
    vec3 scene = sampleTexture(uv, sceneColor).rgb;
    vec3 lc = lights[0].color;
    vec3 result;
    for (int k = 0; k < 3; ++k)
    result[k] = linearToSrgb(min(srgbToLinear(scene[k]) + L * srgbToLinear(lc[k]), 1.0));

    outColor = vec4(result, 1.0);
}