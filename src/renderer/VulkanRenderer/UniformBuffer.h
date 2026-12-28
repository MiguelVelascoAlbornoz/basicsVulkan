#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>
#include "vulkan/vulkan_core.h"
class VulkanDevice;

/**
 * write() guarda en una copia en CPU; flush(frame) la pasa a la copia de la GPU de ese frame.
 */
class UniformBuffer {
public:
    UniformBuffer(VulkanDevice* d, VkDeviceSize size, uint32_t frames);
    ~UniformBuffer();
    UniformBuffer(const UniformBuffer&) = delete;
    UniformBuffer& operator=(const UniformBuffer&) = delete;

    void write(const void* data, size_t offset, size_t bytes) {
        if (offset + bytes > size) throw std::out_of_range("UniformBuffer::write fuera de rango");
        std::memcpy(static_cast<char*>(mapped) + offset, data, bytes);
    }
    void flush(uint32_t frame) { std::memcpy(static_cast<char*>(mapped) + frame * stride, shadow.data(), size); }
    size_t getSize() const { return size; }
    VkDescriptorBufferInfo info(uint32_t frame) const { return {buffer, frame * stride, size}; }

private:
    VulkanDevice* dev;
    size_t size;
    size_t stride = 0;
    std::vector<std::byte> shadow;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = nullptr;
};
