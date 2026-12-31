#include "WorldInterpreter.h"

#include <span>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include "../../renderer/common/Image.h"
#include "ImageLoader.h"
#include "MeshGenerator.h"
#include "ShaderLoader.h"
#include "../../World/Camera.h"
#include "../../World/World.h"

namespace
{
    mat4 getModelMatrix(const Entity& e)
    {
        const mat4 T = translate(mat4(1.0f), e.position);
        const mat4 R = mat4_cast(quat(e.rotation)); // radianes
        const mat4 S = scale(mat4(1.0f), e.scale);
        return T * R * S;
    }
}

WorldInterpreter::WorldInterpreter(const World& world, Renderer& renderer, const Camera& mainCamera)
    : imageLoader(std::make_unique<ImageLoader>()),world(world), renderer(renderer), mainCamera(mainCamera),
      // UniformHandle no tiene constructor por defecto: hay que iniciarlo aquí
      mainCameraUniform(renderer.registerUniformBuffer<vec3, vec3, mat4>())
{
    vertexPosNormalDir3DLayout = renderer.registerVertexLayout(DataType::Vec3, DataType::Vec3);
    vertexPos2DLayout = renderer.registerVertexLayout(DataType::Vec2);

    //Textures
    unsigned char* data;;
    ImageData imageData;
    imageLoader->loadImage("assets/Textures/missing_texture.png", imageData.width, imageData.height,imageData.channels,data,4);
    imageData.channels=4;imageData.use = ImageUse::Sampled;
    imageData.pixels = std::span(reinterpret_cast<std::byte*>(data), imageData.height*imageData.channels*imageData.width);
    missingTexture=renderer.registerTexture(imageData);
    // Shader stages
    auto stage = [&](ShaderType type, const char* path) {
        return renderer.registerShaderStage({.type = type, .src = ShaderLoader::readFile(path)});
    };
    const auto vertexShader = stage(ShaderType::Vertex, "assets/shaders/vert/default.vert");
    const auto fragmentShader = stage(ShaderType::Fragment, "assets/shaders/frag/default.frag");
    const auto lightFragmentShader = stage(ShaderType::Fragment, "assets/shaders/frag/no_light.frag");
    const auto postProcessVertex = stage(ShaderType::Vertex, "assets/shaders/vert/postProcess.vert");
    const auto postProcessFragment = stage(ShaderType::Fragment, "assets/shaders/frag/postProcess.frag");

    // Resources
    constantInAllDrawsResourceLayout = renderer.registerResourceLayout({
        {.binding = 0, .type = BindingType::UniformBuffer,.stages = {ShaderType::Fragment,ShaderType::Vertex}},//Lights
        {.binding = 1, .type = BindingType::UniformBuffer,.stages = {ShaderType::Fragment,ShaderType::Vertex}}, //Camara
        {.binding = 2, .type = BindingType::Texture,.stages = {ShaderType::Fragment,ShaderType::Vertex}} //TestTexture
    });
    constantInAllDrawResourceSet = renderer.registerResourceSet(constantInAllDrawsResourceLayout);
    postProcessResourceLayout = renderer.registerResourceLayout({
        {.binding = 0, .type = BindingType::Texture,.stages = {ShaderType::Fragment,ShaderType::Vertex}},//ColorScene
        {.binding = 1, .type = BindingType::Texture,.stages = {ShaderType::Fragment,ShaderType::Vertex}}//DepthScene
    });
    postProcessResourceSet = renderer.registerResourceSet(postProcessResourceLayout);

    // Shaders
    GraphicShaderSettings settings;
    settings.cullMode = CullMode::Back;
    settings.frontFace = FrontFace::CounterClockwise;
    settings.resourceLayouts = {constantInAllDrawsResourceLayout};
    settings.pushConstantsSize = sizeof(glm::mat4);

    std::vector stages = {vertexShader, fragmentShader};
    normalEntitiesShader = renderer.registerShader(vertexPosNormalDir3DLayout, settings, stages);
    stages = {vertexShader, lightFragmentShader};
    lightEntitiesShader = renderer.registerShader(vertexPosNormalDir3DLayout, settings, stages);

    settings = {};
    settings.resourceLayouts = {constantInAllDrawsResourceLayout, postProcessResourceLayout};
    stages = {postProcessVertex, postProcessFragment};
    postProcessShader = renderer.registerShader(vertexPos2DLayout, settings, stages);

    // Meshes
    std::vector<float> vertices;
    std::vector<uint32_t> indices;
    auto upload = [&](VertexLayoutHandle layout) {
        MeshData data = {.vertices = std::as_bytes(std::span<const float>(vertices)), .indices = indices};
        return renderer.registerMesh(data, layout);
    };
    MeshGenerator::generateSphereMesh(vertices, indices);
    sphereMesh = upload(vertexPosNormalDir3DLayout);
    MeshGenerator::generateQuadMesh(vertices, indices);
    quadMesh = upload(vertexPos2DLayout);

    // Render target de la escena
    RenderTargetSettings targetSettings;
    targetSettings.width = renderer.getScreenWidth();
    targetSettings.height = renderer.getScreenHeight();
    targetSettings.sampledDepth = true;
    sceneRenderTarget = renderer.registerRenderTarget(targetSettings);
    renderer.setClearColor(sceneRenderTarget,0., .0, 0.0); // color de la niebla

    // Uniforms
    lightUniform = renderer.registerUniformArray<Light>(maxLightsCount);
    renderer.linkUniform(constantInAllDrawResourceSet, 0, lightUniform);
    renderer.linkUniform(constantInAllDrawResourceSet, 1, mainCameraUniform);

    SamplerSettings colorSampler = {.filter = Filter::Linear, .address = AddressMode::ClampToEdge};
    SamplerSettings depthSampler = {.filter = Filter::Nearest, .address = AddressMode::ClampToEdge};
    renderer.linkTexture(postProcessResourceSet, 0, &sceneRenderTarget, colorSampler, TargetImage::Color);
    renderer.linkTexture(postProcessResourceSet, 1, &sceneRenderTarget, depthSampler, TargetImage::Depth);
    renderer.linkTexture(constantInAllDrawResourceSet,2,missingTexture,colorSampler, ImageState::ShaderRead);
}

WorldInterpreter::~WorldInterpreter()
{
}

void WorldInterpreter::drawEntities()
{

    renderer.setUniformField<0>(mainCameraUniform,mainCamera.getPosition());
    renderer.setUniformField<1>(mainCameraUniform,mainCamera.getViewDirection());
    renderer.setUniformField<2>(mainCameraUniform,mainCamera.getViewProjectionMatrix());
    for (const auto& entity : world.getEntities())
    {
        renderer.draw(sceneRenderTarget, sphereMesh, normalEntitiesShader, {constantInAllDrawResourceSet},
                      renderer.toPushData(getModelMatrix(*entity)));
    }

    const auto& lights = world.getLightEntities();
    for (size_t i = 0; i < lights.size() && i < maxLightsCount; ++i)
    {
        const Entity& e = lights[i]->entity;
        renderer.setUniformArrayElement(lightUniform, i, Light{e.position, e.scale.x, e.color});
        renderer.draw(sceneRenderTarget, sphereMesh, lightEntitiesShader, {constantInAllDrawResourceSet},
                      renderer.toPushData(getModelMatrix(e)));
    }

    renderer.draw(renderer.getScreenRenderTarget(), quadMesh, postProcessShader,
                  {constantInAllDrawResourceSet, postProcessResourceSet});
}

void WorldInterpreter::resizeRenderTargets(int width, int height)
{
    renderer.resizeRenderTarget(sceneRenderTarget,width, height);
}
