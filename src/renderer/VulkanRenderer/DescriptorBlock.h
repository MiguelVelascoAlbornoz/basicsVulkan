//
// Created by Miguel on 21/12/2026.
//

#ifndef BASICSVULKAN_DESCRIPTORBLOCK_H
#define BASICSVULKAN_DESCRIPTORBLOCK_H
#include <vector>

#include "vulkan/vulkan_core.h"


class UniformBuffer;

struct ImageBinding
{
    VkImageView image = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    VkImageLayout layout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL;
    VkDescriptorType type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    VkShaderStageFlags stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT;
};
struct UniformBinding
{
    //UniformBuffer* uniformBuffer = nullptr;
    VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    VkShaderStageFlags stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_VERTEX_BIT;
};
class VulkanDevice;

/**
 * DescriptorSetLayout  = el "formulario": qué ranuras hay (binding 0: uniform, binding 1: textura...)
    DescriptorSet        = el "formulario relleno": qué buffer/imagen concreta va en cada ranura
    Pipeline             = usa el formulario (vía PipelineLayout) y no le importa qué está relleno
 */
class DescriptorBlock {
public:
    DescriptorBlock(VulkanDevice* dev, VkDescriptorPool pool,const std::vector<UniformBinding>& ub, const std::vector<ImageBinding>& ib);
    ~DescriptorBlock() { destroy(); }

    DescriptorBlock(const DescriptorBlock&) = delete;
    DescriptorBlock& operator=(const DescriptorBlock&) = delete;

    /**
     * Chama-se quando o conteudo do formulario muda
     */
    void update();
    /**
     * Deve llamarse update para realmente actualizar el contenido
     */
    void setImage(uint32_t i, VkSampler sampler, VkImageView view, VkImageLayout layout);


    VkDescriptorSetLayout getLayout() const { return layout; }
    VkDescriptorSet getSet() const { return set; }
private:
    /**
     *Define a estructura o "formulario"
     */
    void build();
    void destroy();
    VulkanDevice* dev; VkDescriptorPool pool;
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
    std::vector<UniformBinding> ub;   // copia guardada: define la estructura
    std::vector<ImageBinding>   ib;
    bool dirty = true;
};


#endif //BASICSVULKAN_DESCRIPTORBLOCK_H
