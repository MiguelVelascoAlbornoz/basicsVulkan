#include "common/Renderer.h"
#include <algorithm>

#include "VulkanRenderer/UniformBuffer.h"
#include "VulkanRenderer/ResourceLayout.h"
#include "VulkanRenderer/ResourceSet.h"
#include "VulkanRenderer/VulkanDevice.h"
#include "VulkanRenderer/VulkanRenderer.h"
#include "Mesh/Mesh.h"
#include "Shader/Shader.h"
#include "Shader/ShaderStage.h"

Renderer::Renderer(void* windowHandle, void* windowInstance)
{
    vkRenderer = std::make_unique<VulkanRenderer>(windowHandle, windowInstance);
}

Renderer::~Renderer()
{
    vkRenderer->waitIdle();
}

MeshHandle Renderer::registerMesh(MeshData& data, VertexLayoutHandle vertexLayoutHandle)
{
    if (!vertexLayouts.contains(vertexLayoutHandle.id)) throw UsageError("registerMesh(): Vertex layout ID not found");
    VertexLayout* vertexLayout = vertexLayouts[vertexLayoutHandle.id].get();
    if (data.vertices.size() % vertexLayout->getStride() != 0) throw UsageError("registerMesh(): Vertex layout not compatible with mesh.");

    auto mesh = std::make_unique<Mesh>(vkRenderer->getVulkanDevice(), data.vertices.data(), data.vertices.size(),
                                       data.indices.data(), data.indices.size(), vertexLayout);
    MeshHandle handle = meshesCount++;
    meshes.emplace(handle.id, std::move(mesh));
    return handle;
}

ResourceLayoutHandle Renderer::registerResourceLayout(const std::vector<ResourceBinding>& bindings)
{
    if (bindings.empty()) throw UsageError("registerResourceLayout(): necesita al menos un binding");
    auto layout = std::make_unique<ResourceLayout>(vkRenderer->getVulkanDevice()->getDevice(), bindings);
    ResourceLayoutHandle handle = resourceLayoutsCount++;
    resourceLayouts.emplace(handle.id, std::move(layout));
    return handle;
}

ResourceSetHandle Renderer::createResourceSet(ResourceLayoutHandle layout)
{
    if (!resourceLayouts.contains(layout.id)) throw UsageError("createResourceSet(): layout no registrado");
    auto set = std::make_unique<ResourceSet>(vkRenderer->getVulkanDevice()->getDevice(),
                                             vkRenderer->getDescriptorPool(), *resourceLayouts[layout.id]);
    ResourceSetHandle handle = resourceSetsCount++;
    resourceSets.emplace(handle.id, std::move(set));
    return handle;
}

void Renderer::link(ResourceSetHandle set, uint32_t binding, const Handle<UniformBuffer>& uniform)
{
    if (!resourceSets.contains(set.id)) throw UsageError("link(): resource set no registrado");
    if (!uniforms.contains(uniform.id)) throw UsageError("link(): uniform no registrado");
    vkRenderer->waitIdle();   // no se puede modificar un set que la GPU este usando
    resourceSets[set.id]->link(binding, *uniforms[uniform.id]);
}

void Renderer::link(ResourceSetHandle set, uint32_t binding, const Handle<UniformArray>& array)
{
    if (!resourceSets.contains(set.id)) throw UsageError("link(): resource set no registrado");
    if (!uniformArrays.contains(array.id)) throw UsageError("link(): uniform array no registrado");
    vkRenderer->waitIdle();
    resourceSets[set.id]->link(binding, *uniformArrays[array.id].buffer);
}

ShaderStageHandle Renderer::registerShaderStage(const ShaderStageDesc& desc)
{
    auto stage = std::make_unique<ShaderStage>(vkRenderer->getVulkanDevice(), desc);
    ShaderStageHandle handle = shaderStagesCount++;
    shaderStages.emplace(handle.id, std::move(stage));
    return handle;
}

ShaderHandle Renderer::registerShader(VertexLayoutHandle vertexLayout, GraphicShaderSettings settings,
                                      const std::vector<ShaderStageHandle>& stagesHandle)
{
    if (!vertexLayouts.contains(vertexLayout.id)) throw UsageError("registerShader(): vertex layout no registrado");
    std::vector<ShaderStage> stages;
    for (auto handle : stagesHandle) {
        if (!shaderStages.contains(handle.id)) throw UsageError("registerShader(): shader stage no registrado");
        stages.push_back(*shaderStages[handle.id]);
    }
    std::vector<const ResourceLayout*> layouts;
    for (auto handle : settings.resourceLayouts) {
        if (!resourceLayouts.contains(handle.id)) throw UsageError("registerShader(): resource layout no registrado");
        layouts.push_back(resourceLayouts[handle.id].get());
    }
    auto shader = std::make_unique<Shader>(vkRenderer->getVulkanDevice(), settings,
                                           vertexLayouts[vertexLayout.id].get(), layouts, stages);
    ShaderHandle handle = shadersCount++;
    shaders.emplace(handle.id, std::move(shader));
    return handle;
}

uint32_t Renderer::createUniformArray(size_t elementsCount, size_t elementSize)
{
    if (elementsCount == 0 || elementSize == 0) throw UsageError("registerUniformArray(): tamaño 0");
    auto buffer = std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(), elementSize * elementsCount,
                                                  FrameSync::MAX_FRAMES_IN_FLIGHT);
    const uint32_t handle = uniformsArrayCount++;
    uniformArrays.emplace(handle, UniformArray{elementSize, elementsCount, std::move(buffer)});
    return handle;
}

void Renderer::createUniform(const Handle<UniformBuffer>& handle, size_t size)
{
    uniforms.emplace(handle.id, std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(), size,
                                                                FrameSync::MAX_FRAMES_IN_FLIGHT));
}

void Renderer::setUniformData(const Handle<UniformBuffer>& h, const void* data, size_t offset, size_t size)
{
    if (!uniforms.contains(h.id)) throw UsageError("setUniformData(): uniform no registrado");
    uniforms[h.id]->write(data, offset, size);
}

void Renderer::writeUniformArray(const Handle<UniformArray>& handle, const void* data, size_t offset, size_t size)
{
    if (!uniformArrays.contains(handle.id)) throw UsageError("writeUniformArray(): array no registrado");
    uniformArrays[handle.id].buffer->write(data, offset, size);
}

void Renderer::draw(const RenderTargetHandle target, const MeshHandle mesh, const ShaderHandle shader,
                    const std::vector<ResourceSetHandle>& sets, const PushData& push)
{
    if (target.id != 0 && !targets.contains(target.id)) throw UsageError("draw(): target no registrado");
    if (!meshes.contains(mesh.id)) throw UsageError("draw(): mesh no registrado");
    if (!shaders.contains(shader.id)) throw UsageError("draw(): shader no registrado");

    const Shader& s = *shaders[shader.id];
    if (s.getVertexLayout() != meshes[mesh.id]->getVertexLayout()) throw UsageError("draw(): vertex layout incompatible");
    if (s.getPushConstantSize() != push.size) throw UsageError("draw(): tamaño de push constant incorrecto");
    if (s.getResourceLayouts().size() != sets.size()) throw UsageError("draw(): numero de resource sets incorrecto");
    for (size_t i = 0; i < sets.size(); ++i) {
        if (!resourceSets.contains(sets[i].id)) throw UsageError("draw(): resource set no registrado");
        const ResourceSet& set = *resourceSets[sets[i].id];
        if (&set.getLayout() != s.getResourceLayouts()[i]) throw UsageError("draw(): layout distinto en set " + std::to_string(i));
        if (!set.isComplete()) throw UsageError("draw(): faltan bindings en set " + std::to_string(i));
    }
    queues[target.id].push_back({shader, mesh, sets, push});
}

void Renderer::endFrame()
{
    if (queues.empty()) return;

    // Solo se escribe en la copia de este frame cuando la GPU ya la ha soltado
    vkRenderer->waitForFrame();
    const uint32_t frame = vkRenderer->currentFrame();
    for (auto& [id, buffer] : uniforms) buffer->flush(frame);
    for (auto& [id, array] : uniformArrays) array.buffer->flush(frame);

    std::vector<PassData> passes;
    for (auto& [targetId, queue] : queues) {
        PassData pass;
        pass.target = targetId == 0 ? nullptr : targets[targetId].get();
        std::ranges::sort(queue, {}, &DrawCommand::shader);
        for (const DrawCommand& command : queue) {
            DrawItem item;
            item.shader = shaders[command.shader.id].get();
            item.mesh = meshes[command.mesh.id].get();
            for (auto set : command.sets) item.sets.push_back(resourceSets[set.id].get());
            item.pushData = command.push.bytes.data();
            item.pushDataSize = command.push.size;
            pass.draws.push_back(std::move(item));
        }
        passes.push_back(std::move(pass));
    }
    vkRenderer->render(passes);
    queues.clear();
}
