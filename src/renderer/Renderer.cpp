//
// Created by Miguel on 21/12/2026.
//

#include "common/Renderer.h"

#include <algorithm>
#include <fstream>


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
MeshHandle Renderer::registerMesh(MeshData& data)
{
    if (size_t vertexSize = calcLayoutStride(data); data.vertices.size() % vertexSize != 0) throw std::invalid_argument("Num of bytes in vertices data incongruous with a single vertex size.");
    auto newMesh = std::make_unique<Mesh>(vkRenderer->getVulkanDevice(), data.vertices.data(),data.vertices.size(), data.indices.data(), data.indices.size());
    MeshHandle handle = meshesCount;
    meshes.emplace(handle,std::move(newMesh));
    meshesCount++;
    return handle;
}

// Lee los dos archivos fuente y crea el Shader. Los pipelines se crean
// más tarde, al dibujar, según el destino.
ShaderHandle Renderer::registerShaderFromSrc(const std::filesystem::path& src,const std::string name, VertexLayoutHandle vertexLayout, GraphicShaderSettings settings)
{
    if (!vertexLayouts.contains(vertexLayout)) throw std::invalid_argument("Vertex layout not registered");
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
        auto newShader = std::make_unique<Shader>(vkRenderer->getVulkanDevice(),vkRenderer->getDescriptorPool(),settings,vertexLayouts[vertexLayout],shaderStages);
        shaders.emplace(handle,std::move(newShader));
        shadersCount++;
        return handle;
    } catch (ShaderCompileException& e)
    {
        throw ShaderCompileException(e,name);
    }
}



// Bytes que ocupa un vértice: suma de los tamaños de sus tipos.
size_t Renderer::calcLayoutStride(const MeshData& data)
{
    size_t stride = 0;
    if (!vertexLayouts.contains(data.layout)) throw std::invalid_argument("No vertex layout registered");
    for (const DataType type :vertexLayouts[data.layout]) stride += getDataTypeSize(type);
    return stride;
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
        pass.target = targets[target].get();
        auto& queue = queues[target];
        std::ranges::sort(queue, {}, &DrawCommand::shader);//Intenciones de comando con el mismo shader quedan juntas (minimiza los bind)
        for (const DrawCommand& command : queue)
        {
            DrawItem item;
            item.mesh = meshes[command.mesh].get();
            item.shader = shaders[command.shader].get();
            pass.draws.push_back(std::move(item));
        }
        queue.clear();
        passes.push_back({std::move(pass)});

    }
    if (passes.empty()) return;
    vkRenderer->render(passes);
}
// Añade el pedido a la cola de su destino.
void Renderer::draw(const RenderTargetHandle target, const MeshHandle mesh,
                    const ShaderHandle shader)
{
    if (!targets.contains(target) && target != 0) throw std::invalid_argument("Target not registered");
    queues[target].push_back({.shader = shader, .mesh = mesh});  // DrawCommand ya no necesita target
}
// Espera a la GPU antes de que se destruyan los recursos.
Renderer::~Renderer()
{
    vkRenderer->waitIdle();  // la GPU puede seguir usando meshes y pipelines
}