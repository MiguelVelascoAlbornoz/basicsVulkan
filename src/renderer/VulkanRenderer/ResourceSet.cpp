#include "ResourceSet.h"
#include "FrameSync.h"
#include "ResourceLayout.h"
#include "UniformBuffer.h"
#include "VulkanConversions.h"
#include "VulkanException.h"
#include "../common/ResourceBinding.h"
#include "../common/RendererException.h"

ResourceSet::ResourceSet(VkDevice device, VkDescriptorPool pool, const ResourceLayout& layout)  : device(device), pool(pool), layout(layout)
{
    std::array<VkDescriptorSetLayout, 1> layouts;
    layouts.fill(layout.get());
    sets.resize(1);
    VkDescriptorSetAllocateInfo info{};
    info.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    info.descriptorPool     = pool;
    info.descriptorSetCount = static_cast<uint32_t>(sets.size());
    info.pSetLayouts        = layouts.data();
    VK_CHECK(vkAllocateDescriptorSets(device, &info, sets.data()));
}

void ResourceSet::link(uint32_t binding, const UniformBuffer& buffer)
{
    {
        bool exists = false;
        for (const ResourceBinding& b : layout.getBindings())
            exists |= b.binding == binding && b.type == BindingType::UniformBuffer;
        if (!exists) throw UsageError("link(): el layout no tiene el binding " + std::to_string(binding));

        for (uint32_t frame = 0; frame < sets.size(); frame++) {
            const VkDescriptorBufferInfo info = buffer.info(frame);
            VkWriteDescriptorSet write{};
            write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            write.dstSet          = sets[frame];
            write.dstBinding      = binding;
            write.descriptorCount = 1;
            write.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            write.pBufferInfo     = &info;
            vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
        }
        linked.insert(binding);
    }
}
void ResourceSet::link(uint32_t binding, const VkDescriptorImageInfo& info,BindingType type)
{
    bool valid = false;
    for (const ResourceBinding& b : layout.getBindings())
        valid |= b.binding == binding && b.type == type;
    if (!valid) throw UsageError("linkImage(): el binding no es del tipo de la imagen que se quiere linkear.");
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = sets[0];
    write.dstBinding = binding;
    write.descriptorCount = 1;
    write.descriptorType = toVk(type);
    write.pImageInfo = &info;
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    linked.insert(binding);
}
bool ResourceSet::isComplete() const
{
    return linked.size() == layout.getBindings().size();
}
