//
// Created by Miguel on 29/12/2026.
//

#ifndef BASICSVULKAN_WORLDINTERPRETER_H
#define BASICSVULKAN_WORLDINTERPRETER_H

class World;
#include "../../renderer/common/Renderer.h"
#include <glm/glm.hpp>
class Camera;
using namespace glm;
struct Light
{
    vec3 position;
    float radius;
    alignas(16) vec3 color;
};
class WorldInterpreter
{
public:
    WorldInterpreter(const World& world,Renderer& renderer,const Camera& mainCamera);
    void drawEntities();
private:
    const World& world;
    Renderer& renderer;
    const Camera& mainCamera;
    ResourceLayoutHandle constantInAllDrawsResourceLayout;
    ResourceSetHandle constantInAllDrawResourceSet;
    ResourceLayoutHandle postProcessResourceLayout;
    ResourceSetHandle postProcessResourceSet;
    UniformHandle<vec3,vec3,mat4> mainCameraUniform;//cameraPos,cameraDir,viewProjMatrix
    UniformArrayHandle<Light> lightUniform;
    VertexLayoutHandle vertexPosNormalDir3DLayout;
    VertexLayoutHandle vertexPos2DLayout;
    ShaderHandle normalEntitiesShader;
    ShaderHandle lightEntitiesShader;
    ShaderHandle postProcessShader;
    MeshHandle sphereMesh;
    MeshHandle quadMesh;
    RenderTargetHandle sceneRenderTarget;
    int maxLightsCount = 3;
};



#endif //BASICSVULKAN_WORLDINTERPRETER_H
