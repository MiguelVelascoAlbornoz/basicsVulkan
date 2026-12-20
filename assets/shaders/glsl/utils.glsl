mat4 lookAtRH(vec3 eye, vec3 center, vec3 up) {
    vec3 f = normalize(center - eye);
    vec3 s = normalize(cross(f, up));
    vec3 u = cross(s, f);
    return mat4(
            s.x,  u.x, -f.x, 0.0,
            s.y,  u.y, -f.y, 0.0,
            s.z,  u.z, -f.z, 0.0,
            -dot(s, eye), -dot(u, eye), dot(f, eye), 1.0
    );
}

// Perspectiva para Vulkan: z en [0,1] y Y invertida
mat4 perspectiveVK(float fovY, float aspect, float n, float fr) {
    float f = 1.0 / tan(fovY * 0.5);
    return mat4(
            f / aspect, 0.0,  0.0,                  0.0,
            0.0,       -f,    0.0,                  0.0,
            0.0,        0.0,  fr / (n - fr),       -1.0,
            0.0,        0.0,  (n * fr) / (n - fr),  0.0
    );
}
