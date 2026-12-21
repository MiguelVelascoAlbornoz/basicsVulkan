//
// Created by Miguel on 21/12/2026.
//

#include "DescriptorBlock.h"

#include "VulkanDevice.h"
#include "VulkanException.h"
#include "../UniformBuffer.h"


DescriptorBlock::DescriptorBlock(VulkanDevice* dev, VkDescriptorPool pool,const std::vector<UniformBinding>& ub, const std::vector<ImageBinding>& ib) :  ub(std::move(ub)), ib(std::move(ib))
{
    this->dev = dev;
    this->pool = pool;
    try
    {
        build();
    } catch (const VulkanException& e)
    {
        destroy();
        throw;
    }
}

void DescriptorBlock::build()
{
    destroy();

    // ---- descriptor set layout + set: SIEMPRE se recrean (ya no hay shouldCreateDescriptorSet) ----
    std::vector<VkDescriptorSetLayoutBinding> layoutBindings(ub.size() + ib.size());
    uint32_t bindingCount = 0;
    for (size_t i = 0; i < ub.size(); i++, bindingCount++) {
        layoutBindings[bindingCount].binding = bindingCount;
        layoutBindings[bindingCount].descriptorType =ub[i].type;
        layoutBindings[bindingCount].descriptorCount = 1;
        layoutBindings[bindingCount].stageFlags = ub[i].stageFlags;
        layoutBindings[bindingCount].pImmutableSamplers = nullptr;
    }
    for (size_t i = 0; i < ib.size(); i++, bindingCount++) {
        layoutBindings[bindingCount].binding = bindingCount;
        layoutBindings[bindingCount].descriptorType = ib[i].type;
        layoutBindings[bindingCount].descriptorCount = 1;
        layoutBindings[bindingCount].stageFlags = ib[i].stageFlags;
        layoutBindings[bindingCount].pImmutableSamplers = nullptr;
    }

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = static_cast<uint32_t>(layoutBindings.size());
    layoutInfo.pBindings = layoutBindings.data();
    VK_CHECK(vkCreateDescriptorSetLayout(dev->getDevice(), &layoutInfo, nullptr, &layout));

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &layout;
    VK_CHECK(vkAllocateDescriptorSets(dev->getDevice(), &allocInfo, &set));


    update();
}

void DescriptorBlock::update()
{
    if (!dirty) return;
    VkDevice device = dev->getDevice();

    std::vector<VkWriteDescriptorSet> writes;
    std::vector<VkDescriptorBufferInfo> bufferInfos(ub.size());
    std::vector<VkDescriptorImageInfo> imageInfos(ib.size());

    uint32_t bindingCount = 0;
    for (size_t i = 0; i < ub.size(); i++, ++bindingCount) {
        if (ub[i].uniformBuffer == nullptr) continue; //Ignorar, os null nao sao submetidos
        ub[i].uniformBuffer->getBufferInfo(bufferInfos[i]);

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = set;
        write.dstBinding = bindingCount;
        write.dstArrayElement = 0;
        write.descriptorType = ub[i].type;
        write.descriptorCount = 1;
        write.pBufferInfo = &bufferInfos[i];
        writes.push_back(write);
    }

    for (size_t i = 0; i < ib.size(); i++, ++bindingCount) {
        if (ib[i].image == VK_NULL_HANDLE || ib[i].sampler == VK_NULL_HANDLE) continue;
        imageInfos[i].imageLayout = ib[i].layout;
        imageInfos[i].imageView   = ib[i].image;
        imageInfos[i].sampler     = ib[i].sampler;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = set;
        write.dstBinding = bindingCount;
        write.descriptorCount = 1;
        write.descriptorType = ib[i].type;
        write.pImageInfo = &imageInfos[i];
        writes.push_back(write);
    }

    vkUpdateDescriptorSets(device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    dirty = false;
}



void DescriptorBlock::destroy()
{
    if (set != VK_NULL_HANDLE) {
        vkFreeDescriptorSets(dev->getDevice(), pool, 1, &set);
        set = VK_NULL_HANDLE;
    }
    if (layout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(dev->getDevice(), layout, nullptr);
        layout = VK_NULL_HANDLE;
    }
}
void DescriptorBlock::setImage(uint32_t i, VkSampler s, VkImageView v, VkImageLayout l)
{
    if ( i < ib.size())throw std::invalid_argument("DescriptorBlock::setImage: invalid image index");
    dirty = true;
    ib[i].sampler = s;
    ib[i].image    = v;
    ib[i].layout  = l;              // el tipo y los stages NO se tocan
}

