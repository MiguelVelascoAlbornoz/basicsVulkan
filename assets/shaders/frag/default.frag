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

void main() {

    float shininess = 50;
    vec3 objectColor = vec3(1.0f,0.5f,0.0f);
    vec3 ambLightning = vec3(.1f,.1f,.1f);
    float specularCoeficient = 0.5;
    //vec3 color = texture(image,worldPos.xz).xyz;
    vec3 rayDir = (view.pos-worldPos);
    float distanceToPlayer = length(rayDir);
    rayDir = normalize(rayDir);
    vec3 fragNormal = normalize(vertNormal);

    float finalSpecular = 0;
    vec3 diffuse = vec3(0.0f,0.0f,0.0f);
    float totalDiffuse[N_LAMBDA], totalSpecular[N_LAMBDA],fog[N_LAMBDA];//Spectros de luz que llega al ojo
    rgbToSpectrum(fogColor,fog);

    for (int i = 0; i<N_LAMBDA; ++i){
        totalDiffuse[i] = 0;
        totalSpecular[i] = 0;
    }//Inicia en 0

    for (int i = 0; i < lights.length(); ++i) {

        vec3 lightDir = (lights[i].pos - worldPos);
        float distanceToLight =length(lightDir);//Disstancia que hace el rayo desde la luz, hasta el ojo pasando por el objeto
        lightDir = normalize(lightDir);
        float diffuse = min(max(0, dot(lightDir, fragNormal)), 1);

        //SPECULAR
        vec3 R = reflect(-lightDir, fragNormal);
        float specular = diffuse > 0.0 ? pow(max(dot(R, rayDir), 0.0), shininess) : 0.0;


        float s[N_LAMBDA];//Espectro de emision de la luz
        rgbToSpectrum(lights[i].color, s);
        //air absorption
        for (int j = 0; j < N_LAMBDA; ++j) {
            float lambda = LAMBDA_MIN + float(j) * LAMBDA_STEP;
            //La intensidad de emision se disminuye por la transmitancia y por la distancia al cuadrado al foco de emision
            float T = transmitance(distanceToLight - lights[i].radius, lambda);//Luz que se pierde atravez de la niebla
            float geom = s[j] / (distanceToLight * distanceToLight); //luz que se pierda por geometria, las luz se "distribulle" en la superficie a medida que se "expande"
            float indirect =   (1.0 - T)*fog[i] ;
            float direct = geom*T;
            totalDiffuse[j] += (direct+indirect) * diffuse;
            totalSpecular[j] += (direct) * specular;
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
        float surface = totalDiffuse[i] * reflectancia(objectColor, lambda)
        + totalSpecular[i] * specularCoeficient;
        totalDiffuse[i] = attenuation(surface, distanceToPlayer, lambda, fog[i]); // niebla aquí
    }
    vec3 color = spectrumToRgb(totalDiffuse);  // ya sin multiplicar por diffuseColor

    vec3 postLightningColor =color;//+ finalSpecular;
    outColor = vec4(postLightningColor,1.0f);

}