//
// Created by Miguel on 21/12/2026.
//

#include "GraphicsPipeline.h"

#include "ShaderModule.h"
#include "VulkanDevice.h"


GraphicsPipeline::GraphicsPipeline(VulkanDevice* device, VkDescriptorPool descriptorPool, VkRenderPass renderPass, PipelineConfigBase baseConfig, GraphicsState graphicConfig) :
    PipelineBase(device,descriptorPool,baseConfig), graphicConfig(std::move(graphicConfig))
{
    this->renderPass = renderPass;
}

VkPipeline GraphicsPipeline::createPipeline(VkPipelineLayout layoutIn)
{
    //SHADERS LOADING
    std::vector<VkPipelineShaderStageCreateInfo> shaderStages;
    for (ShaderStage stage : base.stages)
    {
        VkPipelineShaderStageCreateInfo stageInfo{};
        stageInfo.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stageInfo.stage  = stage.stage;
        stageInfo.module = stage.module.get()->get();
        stageInfo.pName  = stage.entry;
        shaderStages.push_back(stageInfo);
    }

    //VERTEXMANAGMENT
    VkVertexInputBindingDescription vertexLayout{};
    std::vector<VkVertexInputAttributeDescription> vertexInputBindingDescriptions;
    getVertexDescriptions(vertexLayout,vertexInputBindingDescriptions);

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &vertexLayout;
    vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexInputBindingDescriptions.size());
    vertexInputInfo.pVertexAttributeDescriptions = vertexInputBindingDescriptions.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = graphicConfig.topology;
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
    rasterizer.polygonMode             = graphicConfig.polygonMode;
    rasterizer.lineWidth               = graphicConfig.lineWidth;
    rasterizer.cullMode                = graphicConfig.cullMode;
    rasterizer.frontFace               = graphicConfig.frontFace;
    rasterizer.depthBiasEnable         = VK_FALSE;

    // ---- multisampling: ahora usa config.multisamplerSamples correctamente ----
    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable  = graphicConfig.sampleShading ? VK_TRUE : VK_FALSE;
    multisampling.minSampleShading     = graphicConfig.sampleShading ? 1.0f : 0.0f;
    multisampling.rasterizationSamples  = static_cast<VkSampleCountFlagBits>(1u << graphicConfig.multisamplerSamples);

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable   = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments    = &colorBlendAttachment;


    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = graphicConfig.depthTest ? VK_TRUE : VK_FALSE;
    depthStencil.depthWriteEnable = graphicConfig.depthWrite ? VK_TRUE : VK_FALSE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount          = shaderStages.size();
    pipelineInfo.pStages             = shaderStages.data();
    pipelineInfo.pVertexInputState   = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState      = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState   = &multisampling;
    pipelineInfo.pColorBlendState    = &colorBlending;
    pipelineInfo.pDynamicState       = &dynamicState;
    pipelineInfo.layout              = layoutIn;
    pipelineInfo.renderPass          = renderPass;
    pipelineInfo.subpass             = 0;
    pipelineInfo.pDepthStencilState  = graphicConfig.depthTest ? &depthStencil : nullptr;

    VkPipeline ret;
    VK_CHECK (vkCreateGraphicsPipelines(dev->getDevice(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &ret));
    return ret;

}

void GraphicsPipeline::getVertexDescriptions(VkVertexInputBindingDescription& binding, std::vector<VkVertexInputAttributeDescription>& attributes)
{
    int offset = 0;

    for (const AttribType::INPUT_TYPES input : graphicConfig.vertexAttributes) {
        VkVertexInputAttributeDescription attributeDescription{};
        const AttribType* attribType = AttribType::getAttribFromInputType(input);
        attributeDescription.binding  = 0; // Asumiendo un solo binding
        attributeDescription.location = static_cast<uint32_t>(attributes.size());
        attributeDescription.format   = attribType->format;
        attributeDescription.offset   = offset;
        offset += static_cast<int>(attribType->size); // Incrementar el offset según el tamaño del tipo de entrada
        attributes.push_back(attributeDescription);
    }
    binding.binding = 0;
    binding.stride = offset; // al terminar el loop, offset == stride total
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
}
