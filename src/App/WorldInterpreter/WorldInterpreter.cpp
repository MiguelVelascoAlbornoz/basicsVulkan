//
// Created by Miguel on 29/12/2026.
//

#include "WorldInterpreter.h"

#include "MeshGenerator.h"
#include "ShaderLoader.h"
#include "../../World/World.h"

WorldInterpreter::WorldInterpreter(const World& world, Renderer& renderer,const Camera& mainCamera) : world(world),
    renderer(renderer), mainCamera(mainCamera)
{
    vertexPosNormalDir3DLayout = renderer.registerVertexLayout(DataType::Vec3, DataType::Vec3);
    vertexPos2DLayout = renderer.registerVertexLayout(DataType::Vec2);

    //Criar shader stages (basicamente compilacion de un src)
    ShaderStageDesc desc = {ShaderType::Fragment, ShaderLoader::readFile("assets/shaders/frag/default.frag")};
    ShaderStageHandle fragmentShader = renderer.registerShaderStage(desc);

    desc = {ShaderType::Fragment, ShaderLoader::readFile("assets/shaders/frag/no_light.frag")};
    ShaderStageHandle lightFragmentShader = renderer.registerShaderStage(desc);


    desc = {ShaderType::Vertex, ShaderLoader::readFile("assets/shaders/vert/default.vert")};
    ShaderStageHandle vertexShader = renderer.registerShaderStage(desc);

    ShaderStageHandle postProcessFragment = renderer.registerShaderStage({
        .type = ShaderType::Fragment, .src = ShaderLoader::readFile("assets/shaders/frag/postProcess.frag")
    });
    ShaderStageHandle postProcessVertex = renderer.registerShaderStage({
        .type = ShaderType::Vertex, .src = ShaderLoader::readFile("assets/shaders/vert/postProcess.vert")
    });

    //Resources
    constantInAllDrawsResourceLayout = renderer.registerResourceLayout({
        {.binding = 0, .type = BindingType::UniformBuffer}, {.binding = 1, .type = BindingType::UniformBuffer}
    });
    constantInAllDrawResourceSet = (renderer.registerResourceSet(constantInAllDrawsResourceLayout));
    postProcessResourceLayout = renderer.registerResourceLayout({
        {.binding = 0, .type = BindingType::Texture}, {.binding = 1, .type = BindingType::Texture}
    });
    postProcessResourceSet = renderer.registerResourceSet(postProcessResourceLayout);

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
    stages = {postProcessFragment, postProcessVertex};
    postProcessShader = renderer.registerShader(vertexPos2DLayout, settings, stages);

    //Criar os meshes
    std::vector<float> vertices;
    std::vector<uint32_t> indices;

    MeshGenerator::generateSphereMesh(vertices, indices);
    std::span<const float> floats(vertices);
    std::span<const std::byte> bytes = std::as_bytes(floats);
    MeshData data = {.vertices = bytes, .indices = indices};
    sphereMesh = renderer.registerMesh(data, vertexPosNormalDir3DLayout);

    vertices = {};
    indices = {};
    MeshGenerator::generateQuadMesh(vertices, indices);
    floats = std::span<const float>(vertices);
    bytes = std::as_bytes(floats);
    data = {.vertices = bytes, .indices = indices};
    quadMesh = renderer.registerMesh(data, vertexPos2DLayout);

    //Render target
    RenderTargetSettings targetSettings;
    targetSettings.width = renderer.getScreenWidth();
    targetSettings.height = renderer.getScreenHeight();
    targetSettings.sampledDepth = true;
    sceneRenderTarget = renderer.registerRenderTarget(targetSettings);

    //Uniforms
    lightUniform = renderer.registerUniformArray<Light>(maxLightsCount);
    renderer.linkUniform(constantInAllDrawResourceSet, 0, lightUniform);

    mainCameraUniform = renderer.registerUniformBuffer<vec3, vec3, mat4>();
    renderer.linkUniform(constantInAllDrawResourceSet, 1, mainCameraUniform);

    SamplerSettings sampler = {.filter = Filter::Linear, .address = AddressMode::ClampToEdge};
    RenderTargetHandle* a = &sceneRenderTarget;
    renderer.linkTexture(postProcessResourceSet, 0, a, sampler, TargetImage::Color);
    renderer.linkTexture(postProcessResourceSet, 1, a, sampler, TargetImage::Depth);
}

void WorldInterpreter::drawEntities()
{
    for (const auto& entity : world.getEntities())
    {

    }
}
