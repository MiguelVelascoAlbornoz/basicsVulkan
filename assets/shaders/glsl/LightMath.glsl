// RGB -> espectro de emision, 380..730 nm cada 10 nm
vec3 fogColor = vec3(.3, .3, .3);// sRGB
struct LightData {
    vec3 pos;
    float radius;
    vec3 color;
};
layout(std140, binding = 0) uniform Lights {
    LightData lights[1];
} ;


const int N_LAMBDA = 36;
const float LAMBDA_MIN = 380.0;
const float LAMBDA_STEP = 10.0;

const float BASE_R[N_LAMBDA] = float[N_LAMBDA](
        0.00531, 0.01387, 0.02356, 0.03220, 0.03759, 0.03797,
        0.03272, 0.02283, 0.01159, 0.00317, 0.00000, 0.00000,
        0.00000, 0.00000, 0.00000, 0.00000, 0.00000, 0.00000,
        0.01559, 0.08191, 0.20598, 0.37435, 0.56173, 0.73954,
        0.88315, 0.97637, 1.01258, 0.99335, 0.92598, 0.82095,
        0.69004, 0.54516, 0.39784, 0.25916, 0.13975, 0.04996);
const float BASE_G[N_LAMBDA] = float[N_LAMBDA](
        0.00000, 0.00000, 0.00000, 0.00000, 0.00000, 0.00000,
        0.00000, 0.00132, 0.04515, 0.14904, 0.30949, 0.50792,
        0.71793, 0.91110, 1.06133, 1.14855, 1.16192, 1.10132,
        0.97676, 0.80640, 0.61347, 0.42253, 0.25553, 0.12816,
        0.04707, 0.00872, 0.00000, 0.00000, 0.00000, 0.00000,
        0.00000, 0.00000, 0.00000, 0.00000, 0.00000, 0.00000);
const float BASE_B[N_LAMBDA] = float[N_LAMBDA](
        0.09491, 0.25728, 0.45959, 0.67418, 0.87337, 1.03042,
        1.12276, 1.13722, 1.07264, 0.93956, 0.75837, 0.55558,
        0.35900, 0.19353, 0.07704, 0.01587, 0.00000, 0.00000,
        0.00000, 0.00000, 0.00000, 0.00000, 0.00406, 0.01292,
        0.02409, 0.03455, 0.04211, 0.04579, 0.04564, 0.04228,
        0.03661, 0.02953, 0.02188, 0.01442, 0.00785, 0.00283);

float srgbToLinear(float c) {
    return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

// rgb en sRGB [0,1]. espectro[i] corresponde a LAMBDA_MIN + i * LAMBDA_STEP
void rgbToSpectrum(vec3 rgb, out float espectro[N_LAMBDA]) {
    vec3 c = vec3(srgbToLinear(rgb.r), srgbToLinear(rgb.g), srgbToLinear(rgb.b));
    for (int i = 0; i < N_LAMBDA; ++i)
    espectro[i] = c.r * BASE_R[i] + c.g * BASE_G[i] + c.b * BASE_B[i];
}
// --- Espectro -> RGB ---
float lobulo(float x, float mu, float s1, float s2) {
    float t = (x - mu) / (x < mu ? s1 : s2);
    return exp(-0.5 * t * t);
}

// Funciones CIE 1931 (aproximacion de Wyman et al.)
vec3 cie1931(float l) {
    return vec3(
            1.056 * lobulo(l, 599.8, 37.9, 31.0) + 0.362 * lobulo(l, 442.0, 16.0, 26.7)
            - 0.065 * lobulo(l, 501.1, 20.4, 26.2),
            0.821 * lobulo(l, 568.8, 46.9, 40.5) + 0.286 * lobulo(l, 530.9, 16.3, 31.1),
            1.217 * lobulo(l, 437.0, 11.8, 36.0) + 0.681 * lobulo(l, 459.0, 26.0, 13.8));
}

float linearToSrgb(float c) {
    return c <= 0.0031308 ? c * 12.92 : 1.055 * pow(c, 1.0 / 2.4) - 0.055;
}

vec3 spectrumToRgb(float espectro[N_LAMBDA]) {
    // Integral numerica: suma sobre las longitudes de onda
    vec3 xyz = vec3(0.0);
    float sumaY = 0.0;
    for (int i = 0; i < N_LAMBDA; ++i) {
        vec3 cmf = cie1931(LAMBDA_MIN + float(i) * LAMBDA_STEP);
        xyz += espectro[i] * cmf;
        sumaY += cmf.y;
    }
    xyz /= sumaY;

    // XYZ -> sRGB lineal (mat3 va por columnas)
    const mat3 M = mat3(
            3.2404542, -0.9692660,  0.0556434,
            -1.5371385,  1.8760108, -0.2040259,
            -0.4985314,  0.0415560,  1.0572270);
    vec3 rgb = clamp(M * xyz, 0.0, 1.0);
    return vec3(linearToSrgb(rgb.r), linearToSrgb(rgb.g), linearToSrgb(rgb.b));
}
float reflectancia(vec3 diffuse, float lambda) {   // diffuse en lineal
    float wB = 1.0 - smoothstep(470.0, 520.0, lambda);
    float wR = smoothstep(560.0, 610.0, lambda);
    float wG = 1.0 - wB - wR;
    return diffuse.r * wR + diffuse.g * wG + diffuse.b * wB;
}
float absorption(float waveLength){
    return pow(10,10)/(pow(waveLength,4));
}
//Fraccion de intensidad de luz que sobrevivie tras un percurso, osea (Ifinal/Iinicial)
float transmitance(float distance, float lambda) {
    //Como la abporption de la niebla es constante a lo largo de la trayectoria se resuelve en distancia*absorpccion
    return exp(-absorption(lambda) * distance);
}

//Multiplica la intensidad final por la transmitancia dando la intensidad
//se suma la luz que el fog aporta para ese lambda dado tambien
float attenuation(float intensity, float distance, float lambda,float fogInLight) {
    float T = transmitance(distance, lambda); //Transmittance
    //intensity*T corresponde al factor de luz que se pierde
    //(1-T)*fogInLight al factor de luz que entra a la niebla
    return intensity * T+ (1-T)*fogInLight;
}
#define PI 3.14159265359
//theta dot(-LightDir
float miePhase(float cosTheta, float g) {
    float g2 = g * g;

    float denominator = pow(
            max(1.0 + g2 - 2.0 * g * cosTheta, 1e-6),
            1.5
    );

    return (1.0 - g2) / (4.0 * PI * denominator);
}
float rayleighPhase(float cosTheta) {
    return (3.0 / (16.0 * PI)) * (1.0 + cosTheta * cosTheta);
}
const float TAN_HALF = 0.57735;                  // tan(60° / 2)
const float SIGMA_S  = 1;                     // <= sigma_t (0.1)
const float G        = .8; // ajuste artístico
const int   STEPS    = 16;

void calcIndirectLight(float maxDist, LightData light, vec3 startPos, vec3 rayDir,
        float lightEmission[N_LAMBDA], out float inScatter[N_LAMBDA]) {
    const int STEPS = 16;

    // Punto del rayo más cercano a la luz
    float tc = dot(light.pos - startPos, rayDir);
    float D  = max(length(light.pos - (startPos + rayDir * tc)), light.radius);

    float thetaA = atan(-tc, D);
    float thetaB = atan(maxDist - tc, D);
    float dTheta = (thetaB - thetaA) / float(STEPS);

    float sum[N_LAMBDA];
    for (int i = 0; i < N_LAMBDA; ++i)
    sum[i] = lightEmission[i];
    for (int s = 0; s < STEPS; ++s) {
        float t = tc + D * tan(thetaA + (float(s) + 0.5) * dTheta);
        float x = t - tc;
        float dt = dTheta * (D * D + x * x) / D;   // ancho del tramo que representa la muestra

        vec3 toLight = light.pos - (startPos + rayDir * t);
        float len = length(toLight);
        float dr = max(len, light.radius);
        float phase = rayleighPhase(dot(toLight / max(len, 1e-4), rayDir));
        for (int i = 0; i < N_LAMBDA; ++i){
            float lambda = LAMBDA_MIN + float(i) * LAMBDA_STEP;
            inScatter[i] += sum[i]*SIGMA_S*transmitance(t + dr,lambda) * phase * dt / (dr * dr);
        }

    }

}