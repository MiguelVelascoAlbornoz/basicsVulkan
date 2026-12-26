#ifndef MESH_H
#define MESH_H


class VulkanDevice;
#include <Vulkan/vulkan.h>

#include <vector>
class VertexLayout;
class Mesh {
public:


    Mesh(VulkanDevice* device, const void* data, size_t bufferSize, const uint32_t* indices, size_t indicesCount,const VertexLayout* vertexLayoutHandle);
    void destroyBuffers();
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    void createVertexBuffer(const void* data, size_t bufferSize);

    void createIndexBuffer(const uint32_t* indices, size_t indicesCount);

    void bind(VkCommandBuffer cmd) const;

    void draw(VkCommandBuffer cmd) const;
    const VertexLayout* getVertexLayout() const { return vertexLayout; }
private:
    VulkanDevice* device;
    VkBuffer vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;
    VkBuffer indexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory indexBufferMemory = VK_NULL_HANDLE;
    uint32_t indexCount;
    const VertexLayout* vertexLayout;
};


#endif