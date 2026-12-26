//
// Created by Miguel on 21/12/2026.
//

#include "common/Renderer.h"

#include <algorithm>
#include <fstream>

#include "VulkanRenderer/UniformBuffer.h"
#include "Mesh/Mesh.h"
#include "Shader/Shader.h"
#include "VulkanRenderer/ShaderCompileException.h"
#include "VulkanRenderer/VulkanRenderer.h"

// Crea el backend Vulkan sobre una ventana Win32 (HWND e HINSTANCE).
Renderer::Renderer(void* windowHandle, void* windowInstance)
{
    vkRenderer = std::make_unique<VulkanRenderer>(windowHandle, windowInstance);
    //SwapchainTarget
    targetsCount++; //0 sempre referencia ao screenTarget
}

// Valida el tamaño de los datos, crea el Mesh y le asigna un handle.
MeshHandle Renderer::registerMesh(MeshData& data, Handle<VertexLayout> vertexLayoutHandle)
{
    if (!vertexLayouts.contains(vertexLayoutHandle.id)) throw std::invalid_argument("registerMesh(): Vertex layout ID not found");
    VertexLayout* vertexLayout = vertexLayouts[vertexLayoutHandle.id].get();
    if (data.vertices.size() % vertexLayout->getStride() != 0) throw std::invalid_argument("registerMesh(): Vertex layout not compatible with mesh.");

    auto newMesh = std::make_unique<Mesh>(vkRenderer->getVulkanDevice(), data.vertices.data(),data.vertices.size(), data.indices.data(), data.indices.size(),vertexLayout);
    MeshHandle handle = meshesCount;
    meshes.emplace(handle.id,std::move(newMesh));
    meshesCount++;
    return handle;
}


uint32_t Renderer::createUniformArray(size_t elementsCount, size_t elementSize)
{
    if (elementsCount == 0) throw std::invalid_argument("registerUniformArray(): Uniform array must have at least 1 element.");
    if (elementSize == 0) throw std::invalid_argument("registerUniformArray(): Uniform array element cannot have 0 size.");
    uint32_t handle = uniformsArrayCount;
    auto newUniform =std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),elementSize*elementsCount);
    UniformArray array = {.elementsSize = elementSize,.elementsCount = elementsCount,.buffer = std::move(newUniform)};
    uniformArrays.emplace(handle,std::move(array));
    uniformsArrayCount++;
    return handle;
}

void Renderer::registerUniformBuffer(Handle<UniformBuffer>& handle,size_t uniformBufferSize)
{
    //auto newUniformBuffer = std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevi ce(),totalSize);
    auto newUniform =std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),uniformBufferSize);
    uniforms.emplace(handle.id,std::move(newUniform));
}

void Renderer::linkUniformArrayToShader(Handle<UniformArray>& arrayHandle,ShaderHandle shaderHandle, uint32_t binding)
{
    if (!uniformArrays.contains(arrayHandle.id)) throw std::invalid_argument("linkUniformToShader(): No uniform array registered");
    if (!shaders.contains(shaderHandle.id)) throw std::invalid_argument("linkUniformToShader(): No shader registered");
    Shader* shader = shaders[shaderHandle.id].get();
    const auto uniform = uniformArrays[arrayHandle.id].buffer.get();
    shader->linkUniformBuffer(*uniform,binding);
}
void Renderer::linkUniformToShader(Handle<UniformBuffer>& uniformHandle, ShaderHandle shaderHandle, uint32_t binding)
{
    if (!uniforms.contains(uniformHandle.id)) throw std::invalid_argument("linkUniformToShader(): No uniform registered");
    if (!shaders.contains(shaderHandle.id)) throw std::invalid_argument("linkUniformToShader(): No shader registered");
    Shader* shader = shaders[shaderHandle.id].get();
    const auto uniform = uniforms[uniformHandle.id].get();
    shader->linkUniformBuffer(*uniform,binding);
}

void Renderer::setUniformData(const Handle<UniformBuffer>& h, const void* data, size_t offset, size_t size)
{
    if (!uniforms.contains(h.id)) throw std::invalid_argument("setUniformData(): No uniform registered");
    UniformBuffer* buffer = uniforms[h.id].get();
    buffer->write(data,offset,size);
}

void Renderer::writeUniformArray(Handle<UniformArray>& arrayHandle, const void* array,size_t offset, size_t size)
{
    if (!uniformArrays.contains(arrayHandle.id)) throw std::invalid_argument("setUniformArrayData(): No uniform registered");
    UniformBuffer* buffer = uniformArrays[arrayHandle.id].buffer.get();
    buffer->write(array,offset,size);
}


// Lee los dos archivos fuente y crea el Shader. Los pipelines se crean
// más tarde, al dibujar, según el destino.
ShaderHandle Renderer::registerShaderFromSrc(const std::filesystem::path& src,const std::string name, Handle<VertexLayout>& vertexLayout, GraphicShaderSettings settings)
{
    if (!vertexLayouts.contains(vertexLayout.id)) throw std::invalid_argument("Vertex layout not registered");
    auto vertexPath = src/"vert"/(name+".vert");
    auto fragmentPath = src/"frag"/(name+".frag");
    std::string fragmentCode = readFile(fragmentPath);
    std::string vertexCode = readFile(vertexPath);
    ShaderStageDesc vertexStage;
    ShaderStageDesc fragmentStage;
    vertexStage.type = ShaderType::Vertex;vertexStage.src = vertexCode;
    fragmentStage.type = ShaderType::Fragment;fragmentStage.src = fragmentCode;
    std::vector shaderStages = {vertexStage,fragmentStage};
    try
    {
        ShaderHandle handle = shadersCount;
        auto newShader = std::make_unique<Shader>(vkRenderer->getVulkanDevice(),vkRenderer->getDescriptorPool(),settings,vertexLayouts[vertexLayout.id].get(),shaderStages);
        shaders.emplace(handle.id,std::move(newShader));
        shadersCount++;
        return handle;
    } catch (ShaderCompileException& e)
    {
        throw ShaderCompileException(e,name);
    }
}



// Lee un archivo completo en un string.
std::string Renderer::readFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file)
        throw std::runtime_error("Could not open file: " + path.string());

    const auto size = file.tellg();

    if (size < 0)
        throw std::runtime_error("Could not determine file size");

    std::string buffer(size, '\0');

    file.seekg(0, std::ios::beg);

    if (!file.read(buffer.data(), size))
        throw std::runtime_error("Could not read file: " + path.string());

    return buffer;
}
// Renderer
// Un PassData por cada destino con cola, ordenado por shader.
void Renderer::endFrame()
{
    std::vector<PassData> passes;
    for (auto it = queues.begin(); it != queues.end(); ++it) //Em cada target de queues
    {
        RenderTargetHandle target = it->first;
        PassData pass;
        pass.target = targets[target.id].get();
        auto& queue = queues[target.id];
        std::ranges::sort(queue, {}, &DrawCommand::shader);//Intenciones de comando con el mismo shader quedan juntas (minimiza los bind)
        for (const DrawCommand& command : queue)
        {
            DrawItem item;
            item.mesh = meshes[command.mesh.id].get();
            item.shader = shaders[command.shader.id].get();
            item.pushData = command.push.bytes.data();
            item.pushDataSize = command.push.size;
            if (item.shader->getVertexLayout() != item.mesh->getVertexLayout()) throw std::logic_error("endFrame(): Vertex layout does not match shader layout.");
            pass.draws.push_back(std::move(item));
        }

        passes.push_back({std::move(pass)});

    }
    if (passes.empty()) return;
    vkRenderer->render(passes);
    queues.clear();
}
// Añade el pedido a la cola de su destino.
void Renderer::draw(const RenderTargetHandle target, const MeshHandle mesh,
                    const ShaderHandle shader,PushData push)
{
    if (!targets.contains(target.id) && target != 0) throw std::invalid_argument("Target not registered");

    queues[target.id].push_back({.shader = shader, .mesh = mesh,.push=std::move(push)});  // DrawCommand ya no necesita target
}
// Espera a la GPU antes de que se destruyan los recursos.
Renderer::~Renderer()
{
    vkRenderer->waitIdle();  // la GPU puede seguir usando meshes y pipelines
}