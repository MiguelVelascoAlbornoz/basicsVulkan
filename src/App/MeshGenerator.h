//
// Created by Miguel on 22/12/2026.
//

#ifndef BASICSVULKAN_MESHGENERATOR_H
#define BASICSVULKAN_MESHGENERATOR_H
#include <cstdint>
#include <vector>


class MeshGenerator
{
public:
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


};


#endif //BASICSVULKAN_MESHGENERATOR_H
