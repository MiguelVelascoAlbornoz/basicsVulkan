layout(location = 0) in vec2 uv;      // coordenadas UV interpoladas desde el vertex shader
layout(location = 0) out vec4 outColor;

layout(set= 0,binding = 2) uniform sampler2D testTex;
#include "random.glsl"
#include "glsl/LightMath.glsl"
#include "glsl/View.glsl"

void main() {
    outColor = texture(testTex,uv);
    return;
    float d  = sampleTexture(uv, sceneDepth).r;    // 0 = near, 1 = far (no es lineal)
    vec2 ndc = uv * 2.0 - 1.0;

    mat4 invVP = inverse(view.viewProjectionMatrix);
    vec4 p = invVP * vec4(ndc, d, 1.0);

    vec3 worldPos = p.xyz / p.w;
    float dist  = length(worldPos - view.pos);

    vec3 rayDir = (worldPos - view.pos) / dist;
    // punto del mundo en el plano lejano: da la dirección del rayo
    vec4 farP = invVP * vec4(ndc, 1.0, 1.0);

    // punto del mundo que se ve en este píxel: da dónde termina
    float lightEmission[N_LAMBDA];
    float fog[N_LAMBDA];
    rgbToSpectrum(fogColor, fog);
    rgbToSpectrum(lights[0].color, lightEmission);



    float halo[N_LAMBDA];
    calcIndirectLight(dist,lights[0],view.pos,rayDir,lightEmission, halo);
    for (int i = 0; i < N_LAMBDA; ++i) {
        float lambda = LAMBDA_MIN + float(i) * LAMBDA_STEP;
        halo[i] = fog[i]*(1-transmitance(dist,lambda))+halo[i];
    }


    const float LIGHT_POWER = 1.0;   // prueba entre 50 y 500     // más brillo al mirar hacia la luz

    // después del bucle
    vec3 haloLin = spectrumToRgb(halo);
    for (int k = 0; k < 3; ++k)
    haloLin[k] = srgbToLinear(haloLin[k]) ;

    vec3 sceneColorRgb = sampleTexture(uv, sceneColor).rgb;
    vec3 result;
    for (int k = 0; k < 3; ++k) {
        float c = srgbToLinear(sceneColorRgb[k]);
        float h = 1.0 - exp(-haloLin[k]);            // nunca pasa de 1
        result[k] = linearToSrgb(c + h * (1.0 - c));
    }
    outColor = vec4(result, 1.0);
}