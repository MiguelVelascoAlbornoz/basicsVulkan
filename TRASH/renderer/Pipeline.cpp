#include "Pipeline.h"
#include "PipelineUtils.h"
#include <memory>
#include <iostream>
#include <optional>
#include "../../renderer/VulkanRenderer/VulkanDevice.h"
#include "VertexLayout.h"
#include "UniformBuffer.h"




void Pipeline::updateMSAASamples(int newValue)
{
    config.multisamplerSamples = newValue;
    recreate(this->config,this->renderPass);
}

Pipeline::Pipeline(VulkanDevice* vulkanDevice, VkRenderPass renderPass, PipelineConfig& config, VkDescriptorPool descriptorPool)
{
    this->vulkanDevice = vulkanDevice;
    this->renderPass = renderPass;
    this->descriptorPool = descriptorPool;
    this->config = config;
    buildPipeline();
}
void Pipeline::recreate(std::optional<PipelineConfig> newConfig, VkRenderPass newRenderPass)
{
    vkDeviceWaitIdle(vulkanDevice->getDevice());
    if (newConfig)   config = *newConfig;
    if (newRenderPass != VK_NULL_HANDLE) renderPass = newRenderPass;

    destroyPipelineObjects();
    buildPipeline();
}
void Pipeline::destroyPipelineObjects()
{
    VkDevice device = vulkanDevice->getDevice();

    // 1. Liberar el descriptor set ANTES de destruir su layout
    if (descriptorSet != VK_NULL_HANDLE) {
        vkFreeDescriptorSets(device, descriptorPool, 1, &descriptorSet);
        descriptorSet = VK_NULL_HANDLE;
    }
    if (graphicsPipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, graphicsPipeline, nullptr);
        graphicsPipeline = VK_NULL_HANDLE;
    }
    if (pipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
        pipelineLayout = VK_NULL_HANDLE;
    }
    if (descriptorSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
        descriptorSetLayout = VK_NULL_HANDLE;
    }
}

void Pipeline::buildPipeline()
{
    VkShaderModule vertShaderModule;
    VkShaderModule fragShaderModule;
    std::vector<std::string> macros = {};
    if (!PipelineUtils::loadShader(config.shaderName, vertShaderModule, "vert",vulkanDevice->getDevice(), macros)) {
        error = true;
        return;
    }
    if (!PipelineUtils::loadShader(config.shaderName, fragShaderModule, "frag",vulkanDevice->getDevice(), macros)) {
        error = true;
        vkDestroyShaderModule(vulkanDevice->getDevice(), vertShaderModule, nullptr);
        return;
    }

    VkPipelineShaderStageCreateInfo vertStageInfo{};
    vertStageInfo.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertStageInfo.stage  = VK_SHADER_STAGE_VERTEX_BIT;
    vertStageInfo.module = vertShaderModule;
    vertStageInfo.pName  = "main";

    VkPipelineShaderStageCreateInfo fragStageInfo{};
    fragStageInfo.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragStageInfo.stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragStageInfo.module = fragShaderModule;
    fragStageInfo.pName  = "main";

    VkPipelineShaderStageCreateInfo shaderStages[] = { vertStageInfo, fragStageInfo };//TODO

    VertexLayout layout(config.vertexAttributes);

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &layout.binding;
    vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(layout.attributes.size());
    vertexInputInfo.pVertexAttributeDescriptions = layout.attributes.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = config.topology;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    std::vector dynamicStates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
    dynamicState.pDynamicStates    = dynamicStates.data();

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable        = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode             = config.polygonMode;
    rasterizer.lineWidth               = config.lineWidth;
    rasterizer.cullMode                = config.cullMode;
    rasterizer.frontFace               = config.frontFace;
    rasterizer.depthBiasEnable         = VK_FALSE;

    // ---- multisampling: ahora usa config.multisamplerSamples correctamente ----
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable  = config.sampleShadding ? VK_TRUE : VK_FALSE;
    multisampling.minSampleShading     = config.sampleShadding ? 1.0f : 0.0f;
    multisampling.rasterizationSamples = static_cast<VkSampleCountFlagBits>(1 << config.multisamplerSamples);

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable   = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments    = &colorBlendAttachment;

    // ---- descriptor set layout + set: SIEMPRE se recrean (ya no hay shouldCreateDescriptorSet) ----
    std::vector<VkDescriptorSetLayoutBinding> layoutBindings(config.uniformObjects.size() + config.images.size());
    uint32_t bindingCount = 0;
    for (size_t i = 0; i < config.uniformObjects.size(); i++, bindingCount++) {
        layoutBindings[bindingCount].binding = bindingCount;
        layoutBindings[bindingCount].descriptorType = config.uniformObjects[i].type;
        layoutBindings[bindingCount].descriptorCount = 1;
        layoutBindings[bindingCount].stageFlags = config.uniformObjects[i].stageFlags;
        layoutBindings[bindingCount].pImmutableSamplers = nullptr;
    }
    for (size_t i = 0; i < config.images.size(); i++, bindingCount++) {
        layoutBindings[bindingCount].binding = bindingCount;
        layoutBindings[bindingCount].descriptorType = config.images[i].type;
        layoutBindings[bindingCount].descriptorCount = 1;
        layoutBindings[bindingCount].stageFlags = config.images[i].stageFlags;
        layoutBindings[bindingCount].pImmutableSamplers = nullptr;
    }

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = static_cast<uint32_t>(layoutBindings.size());
    layoutInfo.pBindings = layoutBindings.data();
    vkCreateDescriptorSetLayout(vulkanDevice->getDevice(), &layoutInfo, nullptr, &descriptorSetLayout);

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = descriptorPool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &descriptorSetLayout;
    vkAllocateDescriptorSets(vulkanDevice->getDevice(), &allocInfo, &descriptorSet);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    VkPushConstantRange pushConstantRange{};

    if (config.pushConstantsSize != 0) {
        pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pushConstantRange.offset = 0;
        pushConstantRange.size = config.pushConstantsSize;
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;
    }

    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &descriptorSetLayout;

    if (vkCreatePipelineLayout(vulkanDevice->getDevice(), &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS) {
        std::cout << "(VULKAN) Error in buildPipeline(): No se pudo crear el pipeline layout." << std::endl;
        error = true;
        vkDestroyShaderModule(vulkanDevice->getDevice(), fragShaderModule, nullptr);
        vkDestroyShaderModule(vulkanDevice->getDevice(), vertShaderModule, nullptr);
        return;
    }//TODO

    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = config.depthTestEnable ? VK_TRUE : VK_FALSE;
    depthStencil.depthWriteEnable = config.depthWriteEnable ? VK_TRUE : VK_FALSE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount          = 2;
    pipelineInfo.pStages             = shaderStages;
    pipelineInfo.pVertexInputState   = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState      = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState   = &multisampling;
    pipelineInfo.pColorBlendState    = &colorBlending;
    pipelineInfo.pDynamicState       = &dynamicState;
    pipelineInfo.layout              = pipelineLayout;
    pipelineInfo.renderPass          = renderPass;
    pipelineInfo.subpass             = 0;
    pipelineInfo.pDepthStencilState  = config.depthTestEnable ? &depthStencil : nullptr;


    if (vkCreateGraphicsPipelines(vulkanDevice->getDevice(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &graphicsPipeline) != VK_SUCCESS) {
        std::cout << "(VULKAN) Error in buildPipeline(): No se pudo crear el graphics pipeline." << std::endl;
        error = true;
        vkDestroyShaderModule(vulkanDevice->getDevice(), fragShaderModule, nullptr);
        vkDestroyShaderModule(vulkanDevice->getDevice(), vertShaderModule, nullptr);
        return;
    }

    vkDestroyShaderModule(vulkanDevice->getDevice(), fragShaderModule, nullptr);
    vkDestroyShaderModule(vulkanDevice->getDevice(), vertShaderModule, nullptr);

    #ifdef _DEBUG
    std::cout << "(VULKAN) Pipeline gráfico creado correctamente." << std::endl;
    #endif

    updateDescriptorSet(config.uniformObjects, config.images);
}
void Pipeline::updateDescriptorSet() {
    updateDescriptorSet(config.uniformObjects, config.images);
}
void Pipeline::updateDescriptorSet( std::vector<UniformBinding> uniformObjects,  std::vector<ImageBinding> images)
{

    VkDevice device = vulkanDevice->getDevice();

    std::vector<VkWriteDescriptorSet> writes;
    std::vector<VkDescriptorBufferInfo> bufferInfos(uniformObjects.size());
    std::vector<VkDescriptorImageInfo> imageInfos(images.size());

    uint32_t bindingCount = 0;
    for (size_t i = 0; i < uniformObjects.size(); i++, ++bindingCount) {
        if (uniformObjects[i].uniformBuffer == nullptr) continue;
        uniformObjects[i].uniformBuffer->getBufferInfo(bufferInfos[i]);

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = descriptorSet;
        write.dstBinding = bindingCount;
        write.dstArrayElement = 0;
        write.descriptorType = uniformObjects[i].type;
        write.descriptorCount = 1;
        write.pBufferInfo = &bufferInfos[i];
        writes.push_back(write);
    }

    for (size_t i = 0; i < images.size(); i++, ++bindingCount) {
        if (images[i].image == VK_NULL_HANDLE || images[i].sampler == VK_NULL_HANDLE) continue;
        imageInfos[i].imageLayout = images[i].layout;
        imageInfos[i].imageView   = images[i].image;
        imageInfos[i].sampler     = images[i].sampler;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = descriptorSet;
        write.dstBinding = bindingCount;
        write.descriptorCount = 1;
        write.descriptorType = images[i].type;
        write.pImageInfo = &imageInfos[i];
        writes.push_back(write);
    }

    vkUpdateDescriptorSets(device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    config.images = std::move(images);
    config.uniformObjects = std::move(uniformObjects);
}

void Pipeline::updateShaders()
{
    vkDeviceWaitIdle(vulkanDevice->getDevice());
    recreate(this->config,this->renderPass);
}

Pipeline::~Pipeline()
{
    VkDevice device = vulkanDevice->getDevice();

    if (device != VK_NULL_HANDLE) {
        if (graphicsPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(device, graphicsPipeline, nullptr);
        }
        if (pipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
        }
        if (descriptorSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
        }
    }

}
