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
MeshHandle Renderer::registerMesh(MeshData& data)
{
    if (size_t vertexSize = calcLayoutStride(data); data.vertices.size() % vertexSize != 0) throw std::invalid_argument("Num of bytes in vertices data incongruous with a single vertex size.");
    auto newMesh = std::make_unique<Mesh>(vkRenderer->getVulkanDevice(), data.vertices.data(),data.vertices.size(), data.indices.data(), data.indices.size());
    MeshHandle handle = meshesCount;
    meshes.emplace(handle,std::move(newMesh));
    meshesCount++;
    return handle;
}
/*void Renderer::writeRaw(UniformBufferHandle h, const void* src, size_t size) {
    Uniform& u = uniforms.at(h);
    if (size != u.buffer->getSize()) throw std::invalid_argument("writeRaw: tamano incorrecto: "+std::to_string(size));
    u.buffer->write(src);
}*/

/*void Renderer::writeField(UniformBufferHandle h, size_t index, DataType type,
                          const void* src, size_t size) {
    Uniform& u = uniforms.at(h);
    const Field& f = u.fields.at(index);
    if (f.type != type) throw std::invalid_argument("writeField: tipo incorrecto : " + toString(f.type));
    u.buffer->write(src,f.offset,size);
}*/

UniformArrayHandle Renderer::registerUniformArray(size_t elementsCount, size_t elementSize)
{
    if (elementsCount == 0) throw std::invalid_argument("registerUniformArray(): Uniform array must have at least 1 element.");
    if (elementSize == 0) throw std::invalid_argument("registerUniformArray(): Uniform array element cannot have 0 size.");
    UniformArrayHandle handle = uniformsArrayCount;
    auto newUniform =std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),elementSize*elementsCount);
    UniformArray array = {.elementsSize = elementSize,.elementsCount = elementsCount,.buffer = std::move(newUniform)};
    uniformArrays.emplace(handle,std::move(array));
    uniformsArrayCount++;
    return handle;
}

UniformBufferHandle Renderer::registerUniformBuffer(size_t totalSize)
{
    if (totalSize == 0) throw std::invalid_argument("Uniform buffer cannot have 0 size.");
    UniformBufferHandle handle = static_cast<UniformArrayHandle>(uniformsCount);


    //auto newUniformBuffer = std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),totalSize);
    auto newUniform =std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),totalSize);
    uniformsCount++;
    uniforms.emplace(handle,std::move(newUniform));
    return handle;
}

/*UniformBufferHandle Renderer::registerUniformBuffer(const std::vector<DataType>& layout)
{
    if (layout.size() == 0) throw std::invalid_argument("Uniform buffer cannot have 0 size.");
    UniformBufferHandle handle = uniformsCount;
    std::vector<Field> fields = {};
    std::vector<DataType> processedFields = {};
    size_t offset = 0;
    for (DataType type : layout) {
        const size_t a = getStd140Alignment(type);
        offset = (offset + a - 1) / a * a;
        fields.push_back({.type = type, .offset = offset});
        offset += getDataTypeSize(type);
    }
    const size_t size = (offset + 15) / 16 * 16;

    auto newUniformBuffer = std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),size);
    Uniform newUniform ={.buffer = std::move(newUniformBuffer),.fields = std::move(fields)};
    uniformsCount++;
    uniforms.emplace(handle,std::move(newUniform));
    return handle;
}*/
void Renderer::linkUniformArrayToShader(UniformArrayHandle arrayHandle,ShaderHandle shaderHandle, uint32_t binding)
{
    if (!uniformArrays.contains(arrayHandle)) throw std::invalid_argument("linkUniformToShader(): No uniform array registered");
    if (!shaders.contains(shaderHandle)) throw std::invalid_argument("linkUniformToShader(): No shader registered");
    Shader* shader = shaders[shaderHandle].get();
    const auto uniform = uniformArrays[arrayHandle].buffer.get();
    shader->linkUniformBuffer(*uniform,binding);
}
void Renderer::linkUniformToShader(UniformBufferHandle uniformHandle, ShaderHandle shaderHandle, uint32_t binding)
{
    if (!uniforms.contains(uniformHandle)) throw std::invalid_argument("linkUniformToShader(): No uniform registered");
    if (!shaders.contains(shaderHandle)) throw std::invalid_argument("linkUniformToShader(): No shader registered");
    Shader* shader = shaders[shaderHandle].get();
    const auto uniform = uniforms[uniformHandle].get();
    shader->linkUniformBuffer(*uniform,binding);
}

void Renderer::setUniformData(UniformBufferHandle h, const void* data)
{
    if (!uniforms.contains(h)) throw std::invalid_argument("setUniformData(): No uniform registered");
    UniformBuffer* buffer = uniforms[h].get();
    buffer->write(data);
}

void Renderer::setUniformArray(UniformArrayHandle arrayHandle, const void* array)
{
    if (!uniformArrays.contains(arrayHandle)) throw std::invalid_argument("setUniformArrayData(): No uniform registered");
    UniformBuffer* buffer = uniformArrays[arrayHandle].buffer.get();
    buffer->write(array);
}
void Renderer::setUniformArray(UniformArrayHandle arrayHandle, const void* elementValue, size_t elementIndex)
{
    if (!uniformArrays.contains(arrayHandle)) throw std::invalid_argument("setUniformArrayData(): No uniform registered");
    UniformArray* array = &uniformArrays[arrayHandle];
    array->buffer->write(elementValue,elementIndex*array->elementsSize,array->elementsSize);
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
/*
size_t Renderer::calcUniformSize(const std::vector<DataType>& layout)
{
    size_t offset = 0;

    for (DataType type : layout)
    {
        const size_t alignment = getStd140Alignment(type);
        const size_t size = getDataTypeSize(type);

        offset = alignUp(offset, alignment);
        offset += size;
    }

    // El tamaño total de una estructura std140
    // debe ser múltiplo de 16.
    return alignUp(offset, 16);
}*/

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