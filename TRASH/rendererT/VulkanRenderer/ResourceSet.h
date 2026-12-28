#pragma once
#include <array>
#include <set>
#include "FrameSync.h"
#include "ResourceLayout.h"
#include "UniformBuffer.h"

/** Un grupo de recursos concretos. Internamente, un VkDescriptorSet por frame en vuelo. */
class ResourceSet {
public:
    ResourceSet(VkDevice device, VkDescriptorPool pool, const ResourceLayout& layout)
        : device(device), pool(pool), layout(layout) {
        std::array<VkDescriptorSetLayout, FrameSync::MAX_FRAMES_IN_FLIGHT> layouts;
        layouts.fill(layout.get());
        VkDescriptorSetAllocateInfo info{};
        info.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        info.descriptorPool     = pool;
        info.descriptorSetCount = static_cast<uint32_t>(sets.size());
        info.pSetLayouts        = layouts.data();
        VK_CHECK(vkAllocateDescriptorSets(device, &info, sets.data()));
    }
    ~ResourceSet() { vkFreeDescriptorSets(device, pool, static_cast<uint32_t>(sets.size()), sets.data()); }
    ResourceSet(const ResourceSet&) = delete;
    ResourceSet& operator=(const ResourceSet&) = delete;

    /** La GPU no puede estar usando el set al llamar a esto. */
    void link(uint32_t binding, const UniformBuffer& buffer) {
        bool exists = false;
        for (const ResourceBinding& b : layout.getBindings()) exists |= b.binding == binding;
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
    bool isComplete() const { return linked.size() == layout.getBindings().size(); }
    const ResourceLayout& getLayout() const { return layout; }
    VkDescriptorSet get(uint32_t frame) const { return sets[frame]; }

private:
    VkDevice device;
    VkDescriptorPool pool;
    const ResourceLayout& layout;
    std::array<VkDescriptorSet, FrameSync::MAX_FRAMES_IN_FLIGHT> sets{};
    std::set<uint32_t> linked;
};
