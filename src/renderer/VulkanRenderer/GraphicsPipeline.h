//
// Created by Miguel on 21/12/2026.
//

#ifndef BASICSVULKAN_GRAPHICSPIPELINE_H
#define BASICSVULKAN_GRAPHICSPIPELINE_H
#include "PipelineBase.h"
#include "../common/DataType.h"


class VertexLayout;

struct GraphicsState {          // lo que antes estaba mezclado en PipelineConfig
    VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;
    VkCullModeFlags cullMode = VK_CULL_MODE_NONE;
    VkFrontFace frontFace = VK_FRONT_FACE_CLOCKWISE;
    int multisamplerSamples = 0;
    float lineWidth = 1.0f;
    bool depthTest = true, depthWrite = true, sampleShading = false;
    int msaaPower = 0;
    const VertexLayout* vertexLayout = nullptr;
    size_t colorAttachmentCount = 1;
};

class GraphicsPipeline : public PipelineBase {
public:
    GraphicsPipeline(VulkanDevice*, VkDescriptorPool, VkRenderPass,
                     PipelineConfigBase, GraphicsState);
    void setRenderPass(VkRenderPass rp) { renderPass = rp; rebuild(); }
protected:
    VkRenderPass renderPass = nullptr;
    GraphicsState graphicConfig;
    VkPipelineBindPoint bindPoint() const override { return VK_PIPELINE_BIND_POINT_GRAPHICS; }
    VkShaderStageFlags pushStages() const override { return VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; }
    VkPipeline createPipeline(VkPipelineLayout) override; // aquí va todo el rasterizer, blend, etc.
    void getVertexDescriptions(VkVertexInputBindingDescription& binding,
                               std::vector<VkVertexInputAttributeDescription>& attributes);
};

#endif //BASICSVULKAN_GRAPHICSPIPELINE_H
