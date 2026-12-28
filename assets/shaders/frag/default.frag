#version 450
#include "glsl/random.glsl"
#include "glsl/LightMath.glsl"

layout(location = 0) out vec4 outColor;

layout (location = 1) in vec3 worldPos;
layout (location = 0) in vec3 vertNormal;
layout (location = 2) in struct View {
    vec3 pos;
    vec3 dir;
} view;

struct LightData {
    vec3 pos;
    vec3 color;
};
layout(std140, binding = 0) uniform Lights {
    LightData lights[1];
} ;

float absorption(float waveLength){
     return 0.1;
}

void main() {

    float shininess = 50;
    vec3 objectColor = vec3(1.0f,0.5f,0.0f);
    vec3 ambLightning = vec3(.1f,.1f,.1f);
    float specularCoeficient = 0.2;
    //vec3 color = texture(image,worldPos.xz).xyz;
    vec3 rayDir = (view.pos-worldPos);
    float distanceToPlayer = length(rayDir);
    rayDir = normalize(rayDir);
    vec3 fragNormal = normalize(vertNormal);

    float finalSpecular = 0;
    vec3 diffuse = vec3(0.0f,0.0f,0.0f);
    float totalDiffuse[N_LAMBDA], totalSpecular[N_LAMBDA];//Spectros de luz que llega al ojo
    for (int i = 0; i<N_LAMBDA; ++i){
        totalDiffuse[i] = 0;
        totalSpecular[i] = 0;
    }//Inicia en 0

    for (int i = 0; i < lights.length(); ++i) {

        vec3 lightDir = (lights[i].pos - worldPos);
        float totalDistance = distanceToPlayer + length(lightDir);//Disstancia que hace el rayo desde la luz, hasta el ojo pasando por el objeto
        lightDir = normalize(lightDir);
        float diffuse = min(max(0, dot(lightDir, fragNormal)), 1);

        //SPECULAR
        vec3 R = reflect(-lightDir, fragNormal);
        float specular = diffuse > 0.0 ? pow(max(dot(R, rayDir), 0.0), shininess) : 0.0;


        float s[N_LAMBDA];// Espectro de emision de la luz
        rgbToSpectrum(lights[i].color, s);
        //air absorption
        for (int i = 0; i < N_LAMBDA; ++i) { //En cada punto se calcula la luz que llega al ojo
            float lambda = LAMBDA_MIN + float(i) * LAMBDA_STEP;

            float light = s[i] * exp(-absorption(lambda) * totalDistance);//Transmitancia * Intensidad de la luz
            totalDiffuse[i] += light * diffuse;
            totalSpecular[i] += light * specular;
        }
    }
    //FRESNEL
    //float VdotN = max(dot(rayDir, fragNormal), 0.0);
    //float F0 = 0.02; // Reflectancia base del agua (índice de refracción ~1.33)
    //float fresnel = F0 + (1.0 - F0) * pow(1.0 - VdotN, 5.0);
    //finalSpecular*=fresnel*100;
    //Aplicacion de lightning
    for (int i = 0; i < N_LAMBDA; ++i) {
        float lambda = LAMBDA_MIN + float(i) * LAMBDA_STEP;
        totalDiffuse[i] = totalDiffuse[i] * reflectancia(objectColor, lambda) + totalSpecular[i] * specularCoeficient;
    }
    vec3 color = spectrumToRgb(totalDiffuse);  // ya sin multiplicar por diffuseColor

    vec3 postLightningColor =color+ (ambLightning ) ;//+ finalSpecular;
    outColor = vec4(postLightningColor,1.0f);

}