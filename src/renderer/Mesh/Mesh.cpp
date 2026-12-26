#include "Mesh.h"
#include "../VertexLayout.h"
#include <cstring>
#include "../VulkanRenderer/VulkanDevice.h"
#include "../VulkanRenderer/VulkanException.h"
Mesh::Mesh(VulkanDevice* device, const void* data, size_t bufferSize, const uint32_t* indices, size_t indicesCount,const VertexLayout* vertexLayout)
    : device(device), vertexLayout(vertexLayout)
{
    if (bufferSize % vertexLayout->getStride() != 0)throw std::invalid_argument("Mesh(): VertexLayout stride not compatible with mesh. Stride: " + std::to_string(vertexLayout->getStride()) + ".");
    if (bufferSize == 0)
    {
        throw std::invalid_argument("Invalid vertex/index count");
    }
    try
    {
        createVertexBuffer(data,bufferSize);
        createIndexBuffer(indices,indicesCount);
    } catch (...)
    {
        destroyBuffers();
        throw;
    }
    this->indexCount = indicesCount;
}
void Mesh::destroyBuffers()
{
    if (indexBuffer != VK_NULL_HANDLE) vkDestroyBuffer(device->getDevice(), indexBuffer, nullptr);
    indexBuffer = VK_NULL_HANDLE;
    if (indexBufferMemory != VK_NULL_HANDLE) vkFreeMemory(device->getDevice(), indexBufferMemory, nullptr);
    indexBufferMemory = VK_NULL_HANDLE;
    if (vertexBuffer != VK_NULL_HANDLE) vkDestroyBuffer(device->getDevice(), vertexBuffer, nullptr);
    vertexBuffer = VK_NULL_HANDLE;
    if (vertexBufferMemory != VK_NULL_HANDLE) vkFreeMemory(device->getDevice(), vertexBufferMemory, nullptr);
    vertexBufferMemory = VK_NULL_HANDLE;
}


void Mesh::createVertexBuffer(const void* data, VkDeviceSize bufferSize) {

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingMemory;
    device->createBuffer(bufferSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer, stagingMemory);

    void* mappedMemory;
    VK_CHECK(vkMapMemory(device->getDevice(), stagingMemory, 0, bufferSize, 0, &mappedMemory));
    memcpy(mappedMemory, data,  bufferSize); // "vertices" es tu std::vector<Vertex>
    vkUnmapMemory(device->getDevice(), stagingMemory);

    try
    {
        device->createBuffer(bufferSize,
            VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            vertexBuffer, vertexBufferMemory);
    } catch (...)
    {
        vkDestroyBuffer(device->getDevice(), stagingBuffer, nullptr);
        vkFreeMemory(device->getDevice(), stagingMemory, nullptr);
        throw;
    }

    device->copyBuffer(stagingBuffer, vertexBuffer, bufferSize);

    vkDestroyBuffer(device->getDevice(), stagingBuffer, nullptr);
    vkFreeMemory(device->getDevice(), stagingMemory, nullptr);
}

void Mesh::createIndexBuffer(const uint32_t* indices, size_t indicesCount) {
    const VkDeviceSize bufferSize = sizeof(uint32_t) * indicesCount;

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingMemory;
    device->createBuffer(bufferSize,
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer, stagingMemory);

    void* data;
    VK_CHECK(vkMapMemory(device->getDevice(), stagingMemory, 0, bufferSize, 0, &data));
    memcpy(data, indices, bufferSize);
    vkUnmapMemory(device->getDevice(), stagingMemory);
    try
    {
        device->createBuffer(bufferSize,
            VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            indexBuffer, indexBufferMemory);
    } catch (...)
    {
        vkDestroyBuffer(device->getDevice(), stagingBuffer, nullptr);
        vkFreeMemory(device->getDevice(), stagingMemory, nullptr);
        throw;
    }
    device->copyBuffer(stagingBuffer, indexBuffer, bufferSize);

    vkDestroyBuffer(device->getDevice(), stagingBuffer, nullptr);
    vkFreeMemory(device->getDevice(), stagingMemory, nullptr);
}

void Mesh::bind(const VkCommandBuffer cmd) const {
    const VkBuffer buffers[] = { vertexBuffer };
    VkDeviceSize offsets[] = { 0 };
    vkCmdBindVertexBuffers(cmd, 0, 1, buffers, offsets);
    vkCmdBindIndexBuffer(cmd, indexBuffer, 0, VK_INDEX_TYPE_UINT32);
}

void Mesh::draw(VkCommandBuffer cmd) const {
    vkCmdDrawIndexed(cmd, indexCount, 1, 0, 0, 0);
}
Mesh::~Mesh()
{
    destroyBuffers();
}