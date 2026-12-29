layout(std140, binding = 0) uniform View {
   vec3 pos;
   vec3 direction;
   mat4 viewProjectionMatrix;
} view;