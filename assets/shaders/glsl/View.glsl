layout(std140, binding = 1) uniform View {
   vec3 pos;
   vec3 direction;
   mat4 viewProjectionMatrix;
} view;