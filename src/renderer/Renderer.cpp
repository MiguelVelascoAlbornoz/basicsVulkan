//
// Created by Miguel on 21/12/2026.
//

#include "common/Renderer.h"

#include <algorithm>
#include <fstream>
#include "VulkanRenderer/OffScreenTarget.h"
#include "VulkanRenderer/ResourceLayout.h"
#include "VulkanRenderer/ResourceSet.h"
#include "common/RendererException.h"
#include "common/RenderTargetSettings.h"
#include "VulkanRenderer/UniformBuffer.h"
#include "Mesh/Mesh.h"
#include "Shader/Shader.h"
#include "Shader/ShaderStage.h"
#include "VulkanRenderer/FrameSync.h"
#include "VulkanRenderer/VulkanDevice.h"
#include "VulkanRenderer/VulkanRenderer.h"
#include "SamplerCache.h"
#include "VulkanRenderer/VulkanConversions.h"
#include "common/ResourceBinding.h"
#include "VulkanRenderer/VulkanImage.h"
#include "common/Image.h"
#include "common/VulkanInterop.h"

VulkanNativeHandles VulkanInterop::getHandles(Renderer& r)
{
    VulkanRenderer& vk = *r.vkRenderer;          // privado: permitido por friend
    VulkanDevice& dev = *vk.getVulkanDevice();

    return {
        .instance            = vk.getInstance(),
        .physicalDevice      = dev.getPhysicalDevice(),
        .device              = dev.getDevice(),
        .graphicsQueue       = dev.getGraphicsQueue(),
        .graphicsQueueFamily = dev.getGraphicsQueueFamily(),
        .screenRenderPass    = vk.getRenderPass(),
        .swapchainImageCount = vk.getSwapchainImageCount()
    };
}

void VulkanInterop::setOverlay(Renderer& r, std::function<void(VkCommandBuffer)> overlay)
{
    r.vkRenderer->overlay = std::move(overlay);  // miembro público de VulkanRenderer
}
// Crea el backend Vulkan sobre una ventana Win32 (HWND e HINSTANCE).
Renderer::Renderer(void* windowHandle, void* windowInstance)
{
    vkRenderer = std::make_unique<VulkanRenderer>(windowHandle, windowInstance);
    samplerCache = std::make_unique<SamplerCache>(vkRenderer->getVulkanDevice()->getDevice());
    //SwapchainTarget
    //targetsCount++; //0 sempre referencia ao screenTarget
}

// Valida el tamaño de los datos, crea el Mesh y le asigna un handle.
MeshHandle Renderer::registerMesh(MeshData& data, Handle<VertexLayout> vertexLayoutHandle)
{
    if (!vertexLayouts.contains(vertexLayoutHandle.id)) throw UsageError("registerMesh(): Vertex layout ID not found");
    VertexLayout* vertexLayout = vertexLayouts[vertexLayoutHandle.id].get();
    if (data.vertices.size() % vertexLayout->getStride() != 0) throw UsageError("registerMesh(): Vertex layout not compatible with mesh.");

    auto newMesh = std::make_unique<Mesh>(vkRenderer->getVulkanDevice(), data.vertices.data(),data.vertices.size(), data.indices.data(), data.indices.size(),vertexLayout);
    MeshHandle handle = meshesCount;
    meshes.emplace(handle.id,std::move(newMesh));
    meshesCount++;
    return handle;
}

TextureHandle Renderer::registerTexture(const ImageData& data)
{
    ImageData imageData = data;
    if (!data.pixels.empty())
    {
        imageData.use = ImageUse::CopyDst | imageData.use;
    }
    TextureHandle handle = texturesCount;
    VulkanImageDesc desc = {.width = data.width,.height = data.height,.channels = data.channels,.usage = toVk(imageData.use) };
    auto newTexture = std::make_unique<VulkanImage>(*vkRenderer->getVulkanDevice(),desc);
    if (!data.pixels.empty())
    {
        newTexture->loadImage(data.pixels);
    }
    textures.emplace(handle.id,std::move(newTexture));
    texturesCount++;
    return handle;
}


uint32_t Renderer::createUniformArray(size_t elementsCount, size_t elementSize)
{
    if (elementsCount == 0) throw UsageError("registerUniformArray(): Uniform array must have at least 1 element.");
    if (elementSize == 0) throw UsageError("registerUniformArray(): Uniform array element cannot have 0 size.");
    uint32_t handle = uniformsArrayCount;
    auto newUniform =std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),elementSize*elementsCount,FrameSync::MAX_FRAMES_IN_FLIGHT);
    UniformArray array = {.elementsSize = elementSize,.elementsCount = elementsCount,.buffer = std::move(newUniform)};
    uniformArrays.emplace(handle,std::move(array));
    uniformsArrayCount++;
    return handle;
}

void Renderer::registerUniformBuffer(Handle<UniformBuffer>& handle,size_t uniformBufferSize)
{
    //auto newUniformBuffer = std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevi ce(),totalSize);
    auto newUniform =std::make_unique<UniformBuffer>(vkRenderer->getVulkanDevice(),uniformBufferSize,FrameSync::MAX_FRAMES_IN_FLIGHT);
    uniforms.emplace(handle.id,std::move(newUniform));
}
ResourceLayoutHandle Renderer::registerResourceLayout(const std::vector<ResourceBinding>& bindings)
{
    if (bindings.empty()) throw UsageError("registerResourceLayout(): necesita al menos un binding");
    auto layout = std::make_unique<ResourceLayout>(vkRenderer->getVulkanDevice()->getDevice(), bindings);

    ResourceLayoutHandle handle = resourceLayoutsCount++;
    resourceLayouts.emplace(handle.id, std::move(layout));
    return handle;
}

ResourceSetHandle Renderer::registerResourceSet(ResourceLayoutHandle layout)
{
    if (!resourceLayouts.contains(layout.id)) throw UsageError("createResourceSet(): layout no registrado");
    auto set = std::make_unique<ResourceSet>(vkRenderer->getVulkanDevice()->getDevice(),
                                             vkRenderer->getDescriptorPool(), *resourceLayouts[layout.id]);
    ResourceSetHandle handle = resourceSetsCount++;
    resourceSets.emplace(handle.id, std::move(set));
    return handle;
}

void Renderer::linkUniform(ResourceSetHandle& set, uint32_t binding, const Handle<UniformBuffer>& uniform)
{
    if (!resourceSets.contains(set.id)) throw UsageError("link(): resource set no registrado");
    if (!uniforms.contains(uniform.id)) throw UsageError("link(): uniform no registrado");
    vkRenderer->waitIdle();   // no se puede modificar un set que la GPU este usando
    resourceSets[set.id]->link(binding, *uniforms[uniform.id]);
}
void Renderer::linkUniform(ResourceSetHandle& set, uint32_t binding, const Handle<UniformArray>& uniform)
{
    if (!resourceSets.contains(set.id)) throw UsageError("link(): resource set no registrado");

    vkRenderer->waitIdle();   // no se puede modificar un set que la GPU este usando
    resourceSets[set.id]->link(binding, *uniformArrays[uniform.id].buffer);
}
void Renderer::linkTexture(ResourceSetHandle& set, uint32_t binding, RenderTargetHandle* renderTarget, SamplerSettings& sampler, TargetImage targetImage)
{
    if (!resourceSets.contains(set.id)) throw UsageError("linkTexture(): resource set no registrado");
    if (renderTarget != nullptr && !targets.contains(renderTarget->id)) throw UsageError("linkTexture(): uniform no registrado");
    vkRenderer->waitIdle();   // no se puede modificar un set que la GPU este usando
    const RenderTarget* target = renderTarget == nullptr? vkRenderer->getScreenTarget():targets[renderTarget->id].get();
    targetLinks[std::pair(binding,set.id)] = {.renderTarget = renderTarget->id,.image = targetImage,.sampler = sampler};

    resourceSets[set.id]->link(binding,target->descriptorInfo(targetImage,samplerCache->get(sampler)), BindingType::Texture);
}

void Renderer::linkTexture(ResourceSetHandle& set, uint32_t binding, TextureHandle& texture, SamplerSettings& sampler,ImageState state)
{
    if (!resourceSets.contains(set.id)) throw UsageError("linkTexture(): resource set no registrado");
    if (!textures.contains(texture.id)) throw UsageError("linkTexture():  texture no registrada");
    vkRenderer->waitIdle();
    const VulkanImage* vImage = textures[texture.id].get();
    if (state != ImageState::ShaderRead && state != ImageState::Storage) throw UsageError("linkTexture(): not valid image state for descriptor set");
    resourceSets[set.id]->link(binding, vImage->descriptorInfo(samplerCache->get(sampler),state), state == ImageState::ShaderRead ? BindingType::Texture : BindingType::StorageImage);
}

void Renderer::setClearColor(RenderTargetHandle target, float r, float g, float b, float a)
{
    if (target.id != 0 && !targets.contains(target.id))
        throw UsageError("setClearColor(): target no registrado");

    RenderTarget* t = target.id == 0 ? vkRenderer->getScreenTarget()
                                     : targets.at(target.id).get();
    t->setClearColor(r, g, b, a);
}

void Renderer::setTextureState(TextureHandle image, ImageState state)
{
    if (!textures.contains(image.id))
        throw UsageError("setTextureState(): textura no registrada");
    VulkanImage& tex = *textures[image.id];

    VkImageUsageFlags needed;
    if (state == ImageState::ShaderRead)   needed = VK_IMAGE_USAGE_SAMPLED_BIT;
    else if (state == ImageState::Storage) needed = VK_IMAGE_USAGE_STORAGE_BIT;
    else throw UsageError("setTextureState(): solo ShaderRead o Storage");

    if (!(tex.usageFlags() & needed))
        throw UsageError("setTextureState(): la textura no se registro con ese uso");

    VulkanDevice* device = vkRenderer->getVulkanDevice();
    VkCommandBuffer cmd = device->beginSingleTimeCommands();
    tex.transition(cmd, state);
    device->endSingleTimeCommands(cmd);
}

ShaderStageHandle Renderer::registerShaderStage(const ShaderStageDesc& desc)
{
    auto newShader = std::make_unique<ShaderStage>(vkRenderer->getVulkanDevice(),desc);
    ShaderStageHandle shaderStage = shadersCount;
    shaderStages.emplace(shadersCount,std::move(newShader));
    shadersCount++;
    return shaderStage;
}


void Renderer::setUniformData(const Handle<UniformBuffer>& h, const void* data, size_t offset, size_t size)
{
    if (!uniforms.contains(h.id)) throw UsageError("setUniformData(): No uniform registered");
    UniformBuffer* buffer = uniforms[h.id].get();
    buffer->write(data,offset,size);
}

void Renderer::writeUniformArray(Handle<UniformArray>& arrayHandle, const void* array,size_t offset, size_t size)
{
    if (!uniformArrays.contains(arrayHandle.id)) throw UsageError("setUniformArrayData(): No uniform registered");
    UniformBuffer* buffer = uniformArrays[arrayHandle.id].buffer.get();
    buffer->write(array,offset,size);
}


// Lee los dos archivos fuente y crea el Shader. Los pipelines se crean
// más tarde, al dibujar, según el destino.
ShaderHandle Renderer::registerShader(Handle<VertexLayout>& vertexLayout, GraphicShaderSettings settings,std::vector<ShaderStageHandle>& stagesHandle)
{
    if (!vertexLayouts.contains(vertexLayout.id)) throw UsageError("Vertex layout not registered");
    std::vector<ShaderStage> stages;
    for (auto handle: stagesHandle)
    {
        if (!shaderStages.contains(handle.id)) throw UsageError("Shader stage not registeres");
        stages.push_back(*shaderStages[handle.id].get());
    }
    std::vector<const ResourceLayout*> layouts;
    for (auto handle : settings.resourceLayouts)
    {
        if (!resourceLayouts.contains(handle.id)) throw UsageError("registerShader(): Resource layout not registered");
        layouts.push_back(resourceLayouts[handle.id].get());

    }
    ShaderHandle handle = shadersCount;

    auto newShader = std::make_unique<Shader>(vkRenderer->getVulkanDevice(),settings,vertexLayouts[vertexLayout.id].get(),layouts,stages);
    shaders.emplace(handle.id,std::move(newShader));
    shadersCount++;
    return handle;
}




// Renderer
// Un PassData por cada destino con cola, ordenado por shader.
void Renderer::endFrame()
{
    std::vector<PassData> passes;
    auto addPass = [&](uint32_t id, std::vector<DrawCommand>& queue) {
        PassData pass;
        pass.target = id == 0 ? nullptr : targets.at(id).get();
        std::ranges::sort(queue, {}, &DrawCommand::shader);
        for (const DrawCommand& command : queue) {
            DrawItem item;
            item.shader = shaders.at(command.shader.id).get();
            item.mesh = meshes.at(command.mesh.id).get();
            for (auto set : command.sets) item.sets.push_back(resourceSets.at(set.id).get());
            item.pushData = command.push.bytes.data();
            item.pushDataSize = command.push.size;
            pass.draws.push_back(std::move(item));
        }
        passes.push_back(std::move(pass));
    };

    for (auto& [id, queue] : queues)
        if (id != 0) addPass(id, queue);
    if (auto it = queues.find(0); it != queues.end())
        addPass(0, it->second);   // la pantalla siempre al final
    vkRenderer->render(passes);
    queues.clear();
}
// Añade el pedido a la cola de su destino.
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
    queues[target.id].push_back({shader, mesh, push,sets});
}

void Renderer::resizeRenderTarget(RenderTargetHandle& renderTarget, int width, int height)
{
    if (!targets.contains(renderTarget.id)) throw UsageError("resizeRenderTarget(): target no registrado");
    RenderTarget* target = targets[renderTarget.id].get();
    target->resize({(uint32_t)width, (uint32_t)height});
    for (auto it = targetLinks.begin(); it != targetLinks.end(); ++it)
    {
        if (it->second.renderTarget == renderTarget)
        {
            ResourceSetHandle rsh(it->first.second);
            linkTexture(rsh,it->first.first,&renderTarget,it->second.sampler,it->second.image);
        }
    }
}

// Espera a la GPU antes de que se destruyan los recursos.
Renderer::~Renderer()
{
    vkRenderer->waitIdle();  // la GPU puede seguir usando meshes y pipelines
}
RenderTargetHandle Renderer::registerRenderTarget(const RenderTargetSettings& desc)
{
    RenderTargetHandle handle = targetsCount;
    auto newTarget = std::make_unique<OffscreenTarget>(*vkRenderer->getVulkanDevice(),toVk(desc));
    targets.emplace(handle.id,std::move(newTarget));
    targetsCount++;
    return handle;
}

int Renderer::getScreenHeight() const
{
    return vkRenderer->getScreenHeight();
}

int Renderer::getScreenWidth() const
{
    return vkRenderer->getScreenWidth();
}
