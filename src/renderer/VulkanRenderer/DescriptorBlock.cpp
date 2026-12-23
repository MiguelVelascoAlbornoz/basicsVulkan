//
// Created by Miguel on 21/12/2026.
//

#include "DescriptorBlock.h"

#include "FrameSync.h"
#include "UniformBuffer.h"
#include "VulkanDevice.h"
#include "VulkanException.h"


DescriptorBlock::DescriptorBlock(VulkanDevice* dev, const VkDescriptorPool pool,const std::vector<UniformBinding>& ub, const std::vector<ImageBinding>& ib) :  ub(std::move(ub)), ib(std::move(ib))
{
    this->dev = dev;
    this->pool = pool;
    try
    {
        build();
    } catch ([[maybe_unused]] const VulkanException& e)
    {
        destroy();
        throw;
    }
}

void DescriptorBlock::build()   // llamado solo desde el constructor
{
    std::vector<VkDescriptorSetLayoutBinding> bindings(ub.size());
    for (uint32_t i = 0; i < bindings.size(); i++) {
        bindings[i] = { i, ub[i].type, static_cast<uint32_t>(ub[i].count),
                        ub[i].stageFlags, nullptr };
    }

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
    layoutInfo.pBindings    = bindings.data();
    VK_CHECK(vkCreateDescriptorSetLayout(dev->getDevice(), &layoutInfo, nullptr, &layout));

    std::array<VkDescriptorSetLayout, FrameSync::MAX_FRAMES_IN_FLIGHT> layouts;
    layouts.fill(layout);

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool     = pool;
    allocInfo.descriptorSetCount = static_cast<uint32_t>(sets.size());
    allocInfo.pSetLayouts        = layouts.data();
    VK_CHECK(vkAllocateDescriptorSets(dev->getDevice(), &allocInfo, sets.data()));
}

void DescriptorBlock::setUniform(const uint32_t binding, const UniformBuffer& buffer)
{
    for (uint32_t frame = 0; frame < sets.size(); frame++) {
        const VkDescriptorBufferInfo info = buffer.info(frame);

        VkWriteDescriptorSet write{};
        write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet          = sets[frame];
        write.dstBinding      = binding;
        write.descriptorCount = 1;
        write.descriptorType  = ub.at(binding).type;
        write.pBufferInfo     = &info;
        vkUpdateDescriptorSets(dev->getDevice(), 1, &write, 0, nullptr);
    }
}
/*

void DescriptorBlock::update()
{
    if (!dirty) return;
    VkDevice device = dev->getDevice();

    std::vector<VkWriteDescriptorSet> writes;
    std::vector<VkDescriptorBufferInfo> bufferInfos(ub.size());
    std::vector<VkDescriptorImageInfo> imageInfos(ib.size());

    uint32_t bindingCount = 0;
    or (size_t i = 0; i < ub.size(); i++, ++bindingCount) {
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
    }*/
/*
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
    }*/

   // vkUpdateDescriptorSets(device, static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);
    //dirty = false;
//}



void DescriptorBlock::destroy()
{
    for (VkDescriptorSet set : sets)
    {
        if (set != VK_NULL_HANDLE) {
            vkFreeDescriptorSets(dev->getDevice(), pool, 1, &set);
            set = VK_NULL_HANDLE;
        }
    }

        if (layout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(dev->getDevice(), layout, nullptr);
            layout = VK_NULL_HANDLE;
        }

}
/*
void DescriptorBlock::setImage(const uint32_t i, const VkSampler s, const VkImageView v, const VkImageLayout l)
{
    if ( i < ib.size())throw std::invalid_argument("DescriptorBlock::setImage: invalid image index");
    dirty = true;
    ib[i].sampler = s;
    ib[i].image    = v;
    ib[i].layout  = l;              // el tipo y los stages NO se tocan
}*/

