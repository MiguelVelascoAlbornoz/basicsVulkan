#pragma once
#include <memory>
#include <unordered_map>
#include <vector>
#include "../common/GraphicShaderSettings.h"
#include "../VulkanRenderer/GraphicsPipeline.h"
#include "../RenderTarget.h"

class VulkanDevice;
class VertexLayout;
class ResourceLayout;

class Shader {
public:
    Shader(VulkanDevice* device, GraphicShaderSettings settings, const VertexLayout* vertexLayout,
           std::vector<const ResourceLayout*> resourceLayouts, std::vector<ShaderStage>& stages);
    ~Shader();
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    GraphicsPipeline* getPipeline(VkRenderPass renderPass, const TargetSignature& target);
    const VertexLayout* getVertexLayout() const { return state.vertexLayout; }
    const std::vector<const ResourceLayout*>& getResourceLayouts() const { return resourceLayouts; }
    size_t getPushConstantSize() const { return settings.pushConstantsSize; }
private:
    PipelineConfigBase base;
    GraphicsState state;
    VulkanDevice* device;
    GraphicShaderSettings settings;
    std::vector<const ResourceLayout*> resourceLayouts;
    struct TargetSignatureHash {
        size_t operator()(const TargetSignature& s) const { return TargetSignature::hash(s); }
    };
    std::unordered_map<TargetSignature, std::unique_ptr<GraphicsPipeline>, TargetSignatureHash> pipelines;
};
