# Cambios pequeños a mano

Borra `DescriptorBlock.h` y `DescriptorBlock.cpp`. Añade los archivos nuevos a CMake si los listas uno a uno.

## VulkanRenderer.h
Antes de `struct DrawItem`, añade `class ResourceSet;`. Dentro de `DrawItem`, al final:

    std::vector<const ResourceSet*> sets;

En la parte `public` de `VulkanRenderer`:

    void waitForFrame();
    uint32_t currentFrame() const;

## VulkanRenderer.cpp
Añade `#include "ResourceSet.h"` y:

    void VulkanRenderer::waitForFrame() { frameSync->waitForFrame(); }
    uint32_t VulkanRenderer::currentFrame() const { return frameSync->currentFrame(); }

En `recordCommandBuffer`, justo después del `if (pipeline != bound) {...}`:

    for (uint32_t i = 0; i < d.sets.size(); ++i)
        pipeline->bindSet(cmd, i, d.sets[i]->get(frameSync->currentFrame()));

En `initVulkan`, amplía el pool:

    { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         200 },
    { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 5 } },
    100 );

## GraphicsPipeline.h / .cpp
Quita `VkDescriptorPool` del constructor:

    GraphicsPipeline(VulkanDevice*, VkRenderPass, PipelineConfigBase, GraphicsState);

    GraphicsPipeline::GraphicsPipeline(VulkanDevice* device, VkRenderPass renderPass,
                                       PipelineConfigBase baseConfig, GraphicsState graphicConfig)
        : PipelineBase(device, std::move(baseConfig)), graphicConfig(std::move(graphicConfig))

## ShaderStage.cpp
Cambia `throw new ShaderCompileException(` por `throw ShaderCompileException(`.

## App.cpp
Sustituye `uniformSlots` y los `linkUniform...` (los uniforms se registran igual que antes):

    auto colorLayout = renderer->registerResourceLayout({{0}});
    auto litLayout   = renderer->registerResourceLayout({{0}, {1}});

    settings.resourceLayouts = {litLayout};
    shader = renderer->registerShader(vertexLayout, settings, {vertexShader, fragmentShader});
    settings.resourceLayouts = {colorLayout};
    noLightShader = renderer->registerShader(vertexLayout, settings, {vertexShader, fragmentNoLight});

    litSet = renderer->createResourceSet(litLayout);       // ResourceSetHandle global
    renderer->link(litSet, 0, uniform);
    renderer->link(litSet, 1, lightUniform);
    colorSet = renderer->createResourceSet(colorLayout);   // ResourceSetHandle global
    renderer->link(colorSet, 0, uniform);

Y en el bucle:

    renderer->draw(renderer->getScreenRenderTarget(), mesh, shader, {litSet}, push);
    renderer->draw(renderer->getScreenRenderTarget(), mesh, noLightShader, {colorSet}, push);
