#ifndef BASICSVULKAN_WORLDINTERPRETER_H
#define BASICSVULKAN_WORLDINTERPRETER_H

#include <glm/glm.hpp>
#include "../../renderer/common/Renderer.h"

class ImageLoader;
class World;
class Camera;

// Mismo layout std140 que LightData en LightMath.glsl (32 bytes)
struct Light
{
    glm::vec3 position;
    float radius;
    alignas(16) glm::vec3 color;
};

class WorldInterpreter
{
public:
    WorldInterpreter(const World& world, Renderer& renderer, const Camera& mainCamera);
    ~WorldInterpreter();
    /** Encola todo el frame (escena + post-proceso). Después hay que llamar a renderer.endFrame(). */
    void drawEntities();
    void resizeRenderTargets(int width, int height);
private:
    static constexpr int maxLightsCount = 3;
    std::unique_ptr<ImageLoader> imageLoader;

    const World& world;
    Renderer& renderer;
    const Camera& mainCamera; // sin usar hasta que la cámara llegue a los shaders

    ResourceLayoutHandle constantInAllDrawsResourceLayout;
    ResourceSetHandle constantInAllDrawResourceSet;
    ResourceLayoutHandle postProcessResourceLayout;
    ResourceSetHandle postProcessResourceSet;
    UniformHandle<glm::vec3, glm::vec3, glm::mat4> mainCameraUniform; // pos, dir, viewProj
    UniformArrayHandle<Light> lightUniform;
    VertexLayoutHandle vertexPosNormalDir3DLayout;
    VertexLayoutHandle vertexPos2DLayout;
    ShaderHandle normalEntitiesShader;
    ShaderHandle lightEntitiesShader;
    ShaderHandle postProcessShader;
    MeshHandle sphereMesh;
    MeshHandle quadMesh;
    RenderTargetHandle sceneRenderTarget;
    TextureHandle missingTexture;
};

#endif
