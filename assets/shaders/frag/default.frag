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
layout (std140, binding = 1) uniform Light {
    vec3 pos;
    vec3 color;
} light;


void main() {
    //vec3 color = texture(image,worldPos.xz).xyz;

    vec3 lightDir = normalize(light.pos-worldPos);

    //vec3 playerDir = (cameraUBO.viewPos-worldPos);
    //float distanceToPlayer = length(playerDir);
    //playerDir = normalize(playerDir);

    //DIFFUSE
    vec3 diffuse = min(max(0,dot(lightDir,fragNormal)),1)*light.color;
    //SPECULAR
    //float shininess = 50;
    //vec3 R = reflect(-lightDir, fragNormal);
    //float specular = pow(max(dot(R, playerDir), 0.0), shininess);
    //Aproximacion de fresnel
    //float VdotN = max(dot(playerDir, fragNormal), 0.0);
    //float F0 = 0.02; // Reflectancia base del agua (índice de refracción ~1.33)
    //float fresnel = F0 + (1.0 - F0) * pow(1.0 - VdotN, 5.0);
    //float finalSpecular = specular;

    //Aplicacion de lightning
    vec3 ambLightning = vec3(.1f,.1f,0.1f);
    vec3 postLightningColor = vec3(col.r,col.g,col.b) * (ambLightning + diffuse) ;//+ finalSpecular;
    outColor = vec4(postLightningColor,1.0f);
}