//
// Created by Miguel on 22/12/2026.
//

#ifndef BASICSVULKAN_MESHGENERATOR_H
#define BASICSVULKAN_MESHGENERATOR_H
#include <cstdint>
#include <vector>
#include <glm/glm.hpp>

class MeshGenerator
{
public:


    static void generateSphereMesh(std::vector<float>& vertices, std::vector<std::uint32_t>& indices)
    {
        constexpr float radius = 0.5f;
        constexpr std::uint32_t stacks = 32;   // divisiones de polo a polo
        constexpr std::uint32_t slices = 64;   // divisiones alrededor del eje Y
        constexpr float pi = std::numbers::pi_v<float>;

        vertices.clear();
        indices.clear();

        // Vértices: posición (vec3) + normal (vec3)
        for (std::uint32_t i = 0; i <= stacks; ++i)
        {
            const float theta = pi * static_cast<float>(i) / stacks;

            for (std::uint32_t j = 0; j <= slices; ++j)
            {
                const float phi = 2.0f * pi * static_cast<float>(j) / slices;

                const float x = sin(theta) * cos(phi);
                const float y = cos(theta);
                const float z = sin(theta) * sin(phi);

                vertices.insert(vertices.end(), {x * radius, y * radius, z * radius, x, y, z});
            }
        }

        // Índices: triángulos en sentido antihorario vistos desde fuera
        for (std::uint32_t i = 0; i < stacks; ++i)
        {
            for (std::uint32_t j = 0; j < slices; ++j)
            {
                const std::uint32_t a = i * (slices + 1) + j;   // arriba
                const std::uint32_t b = a + slices + 1;         // abajo
                const std::uint32_t c = a + 1;                  // arriba, siguiente
                const std::uint32_t d = b + 1;                  // abajo, siguiente

                if (i != 0)
                    indices.insert(indices.end(), {a, c, b});

                if (i != stacks - 1)
                    indices.insert(indices.end(), {c, d, b});
            }
        }
    }
    static void generateCubeMesh(std::vector<float>& vertices, std::vector<std::uint32_t>& indices)
    {
        std::vector cubeVertices = {
            //y+                //Normal
            0.5f, 0.5f, 0.5f,  0.0f,1.0f,0.0f,  //1
            0.5f, 0.5f, -0.5f,  0.0f,1.0f,0.0f, //2
            -0.5f, 0.5f, 0.5f,  0.0f,1.0f,0.0f, //3
            -0.5f, 0.5f, -0.5f,  0.0f,1.0f,0.0f,//4

            //y-               //Normal
           0.5f, -0.5f, 0.5f,  0.0f,-1.0f,0.0f,   //5
           0.5f, -0.5f, -0.5f,  0.0f,-1.0f,0.0f,  //6
           -0.5f, -0.5f, 0.5f,  0.0f,-1.0f,0.0f,  //7
           -0.5f, -0.5f, -0.5f,  0.0f,-1.0f,0.0f, //8

            //x+               //Normal
           0.5f, 0.5f, 0.5f,  1.0f,0.0f,0.0f,   //9
           0.5f, 0.5f, -0.5f, 1.0f,0.0f,0.0f,  //10
           0.5f, -0.5f, 0.5f, 1.0f,0.0f,0.0f,  //11
           0.5f, -0.5f, -0.5f,1.0f,0.0f,0.0f, //12

            //x-               //Normal
           -0.5f, 0.5f, 0.5f,  -1.0f,0.0f,0.0f,   //13
           -0.5f, 0.5f, -0.5f, -1.0f,0.0f,0.0f,  //14
           -0.5f, -0.5f, 0.5f, -1.0f,0.0f,0.0f,  //15
           -0.5f, -0.5f, -0.5f,-1.0f,0.0f,0.0f, //16

            //z+                //Normal
           0.5f, 0.5f, 0.5f,  0.0f,0.0f,1.0f,   //17
           -0.5f, 0.5f, 0.5f, 0.0f,0.0f,1.0f,  //18
           0.5f, -0.5f,0.5f, 0.0f,0.0f,1.0f,  //19
           -0.5f, -0.5f,0.5f, 0.0f,0.0f,1.0f, //20

            //z-                //Normal
           0.5f, 0.5f, -0.5f,  0.0f,0.0f,-1.0f,   //21
           -0.5f, 0.5f,-0.5f, 0.0f,0.0f,-1.0f,  //22
           0.5f, -0.5f,-0.5f, 0.0f,0.0f,-1.0f,  //23
           -0.5f, -0.5f,-0.5f, 0.0f,0.0f,-1.0f, //24

        };
        std::vector<uint32_t> cubeIndices = {
            0, 1, 2,     1, 3, 2,      // Y+
        4, 6, 5,     5, 6, 7,      // Y-
8, 10, 9,    9, 10, 11,    // X+ (igual)
12, 13, 14,  13, 15, 14,   // X- (igual)
16, 17, 18,  17, 19, 18,   // Z+
20, 22, 21,  21, 22, 23    // Z-
        };
        vertices= std::move(cubeVertices);
        indices= std::move(cubeIndices);
    }
    static void generateQuadMesh(
        std::vector<float>& vertices,
        std::vector<std::uint32_t>& indices
    ) {
        // Position (x, y) + UV (u, v)
        vertices = {
            // Position       // UV
            -1.0f, -1.0f,     0.0f, 0.0f,
             1.0f, -1.0f,     1.0f, 0.0f,
             1.0f,  1.0f,     1.0f, 1.0f,
            -1.0f,  1.0f,     0.0f, 1.0f
        };

        indices = {
            0, 1, 2,
            2, 3, 0
        };
    }

};


#endif //BASICSVULKAN_MESHGENERATOR_H
