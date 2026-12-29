layout(location = 0) in vec2 uv;      // coordenadas UV interpoladas desde el vertex shader
layout(location = 0) out vec4 outColor;

#include "random.glsl"
#include "glsl/LightMath.glsl"
void main() {
    float color = vec3(sampleTexture(uv,sceneDepth)).r;
    //if (color == vec3(0.0f,0.0f,0.0f)) color = fogColor;
    outColor = vec4(vec3(pow(color,10)),1.0f);

    //float dither = randomFloat(uv.x*124567+uv.y*1456789);
    //outColor.rgb += dither*0.001;
}