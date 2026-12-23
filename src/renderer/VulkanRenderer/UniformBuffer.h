#pragma once
#include <cstring>

#include "vulkan/vulkan_core.h"
class VulkanDevice;

/**
 * frames basicamente dice cuantas copias de este uniform hay para que no se pisen al leer.
 * size es el tamaño total util encuanto stride es ese tamaño con align (size+align)
 * write actualiza de una vez el falor del shader e info se usa para crear el descriptorLayout en el pipeline
 */
class UniformBuffer {
public:
    /**
     *

     * @param d device de vulkan
     * @param size tamaño de la data total, si es un array es el total
     * @param frames basicamente el numero de copias que existe de la data
     */
    UniformBuffer(VulkanDevice* d, VkDeviceSize size, uint32_t frames = 1);
    ~UniformBuffer();
    UniformBuffer(const UniformBuffer&) = delete;
    UniformBuffer& operator=(const UniformBuffer&) = delete;

    /**
     * Hace write a toda la mapped memoria por lo qual data tiene que tener el mismo numero de bytes que el buffer entero
     */
    void write(const void* data, const uint32_t frame = 0) {
        std::memcpy(static_cast<char*>(mapped) + frame * stride, data, size);
    }

    /**
     * Hace write a la map memory de una zona mas especifica
     */
    void write(const void* data,size_t offset, size_t size, uint32_t frame = 0)
    {
        std::memcpy(
            static_cast<char*>(mapped) + frame * stride + offset,
            data,
            size
        );
    }
    size_t getSize(){return this->size;}
    VkDescriptorBufferInfo info(const uint32_t frame = 0) const { return {buffer, frame * stride, size}; }

private:
    VulkanDevice* dev;

    size_t size;
    size_t stride = 0;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = nullptr;
};
