#ifndef BASICSVULKAN_RENDERER_H
#define BASICSVULKAN_RENDERER_H
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>
#include "UniformHandle.h"
#include "UniformArrayHandle.h"
#include "DataType.h"
#include "../VertexLayout.h"
#include "GraphicShaderSettings.h"
#include "ResourceBinding.h"
#include "RendererException.h"

class UniformBuffer;
class RenderTarget;
class Shader;
class VulkanRenderer;
class Mesh;
class ShaderStage;

using MeshHandle         = Handle<Mesh>;
using ShaderHandle       = Handle<Shader>;
using VertexLayoutHandle = Handle<VertexLayout>;
using RenderTargetHandle = Handle<RenderTarget>;
using ShaderStageHandle  = Handle<ShaderStage>;

struct MeshData {
    std::span<const std::byte> vertices;
    std::span<const uint32_t> indices;
};
struct UniformArray {
    size_t elementsSize;
    size_t elementsCount;
    std::unique_ptr<UniformBuffer> buffer;
};
struct PushData {
    std::array<std::byte, 128> bytes{};
    uint32_t size = 0;
};

/**
 * Uso: registrar layouts -> crear shaders, meshes y resource sets -> draw() y endFrame().
 */
class Renderer
{
public:
    Renderer(void* windowHandle, void* windowInstance);
    ~Renderer();
    RenderTargetHandle getScreenRenderTarget() {return 0;}

    template <typename... Args>
     requires (std::same_as<Args, DataType> && ...)
    VertexLayoutHandle registerVertexLayout(Args... args)
    {
        auto types = std::vector<DataType>{args...};
        if (types.empty()) throw UsageError("VertexLayout tiene que contener al menos un elemento");
        VertexLayoutHandle handle = vertexLayoutsCount++;
        vertexLayouts.emplace(handle.id, std::make_unique<VertexLayout>(types));
        return handle;
    }
    MeshHandle registerMesh(MeshData& data, VertexLayoutHandle vertexLayoutHandle);

    ResourceLayoutHandle registerResourceLayout(const std::vector<ResourceBinding>& bindings);
    ResourceSetHandle createResourceSet(ResourceLayoutHandle layout);
    void link(ResourceSetHandle set, uint32_t binding, const Handle<UniformBuffer>& uniform);
    void link(ResourceSetHandle set, uint32_t binding, const Handle<UniformArray>& array);

    ShaderStageHandle registerShaderStage(const ShaderStageDesc& desc);
    ShaderHandle registerShader(VertexLayoutHandle vertexLayout, GraphicShaderSettings settings,
                                const std::vector<ShaderStageHandle>& stagesHandle);

    template<typename T>
    UniformArrayHandle<T> registerUniformArray(size_t count)
    {
        static_assert(sizeof(T) % 16 == 0, "std140: cada elemento del array debe medir un multiplo de 16 bytes");
        return UniformArrayHandle<T>(createUniformArray(count, sizeof(T)));
    }
    template<typename... T>
    UniformHandle<T...> registerUniformBuffer()
    {
        static_assert(sizeof...(T) > 0);
        UniformHandle<T...> handle(uniformsCount);
        createUniform(handle, handle.getSize());
        uniformsCount++;
        return handle;
    }
    template<typename T, size_t N>
    void setUniformArray(UniformArrayHandle<T>& handle, const T (&array)[N])
    {
        writeUniformArray(handle, &array, 0, N * sizeof(T));
    }
    template<typename T>
    void setUniformArrayElement(UniformArrayHandle<T>& handle, size_t index, const T& value)
    {
        writeUniformArray(handle, &value, index * sizeof(T), sizeof(T));
    }
    template<size_t Field, typename... T, typename S>
    void setUniformField(UniformHandle<T...> handle, const S& data)
    {
        static_assert(Field < sizeof...(T), "setUniformField: ese field no existe (los indices empiezan en 0)");
        if constexpr (Field < sizeof...(T)) {
            using Expected = std::tuple_element_t<Field, std::tuple<T...>>;
            [[maybe_unused]] CheckUniformFieldType<Expected, std::remove_cvref_t<S>> check;
            setUniformData(handle, &data, handle.getOffset(Field), sizeof(S));
        }
    }
    template<typename T>
    PushData toPushData(const T& object)
    {
        static_assert(std::is_trivially_copyable_v<T>, "El tipo no se puede copiar byte a byte");
        static_assert(sizeof(T) <= 128, "El objeto no cabe en los 128 bytes");
        static_assert(sizeof(T) % 4 == 0, "El tamaño de una push constant debe ser multiplo de 4");
        PushData push;
        std::memcpy(push.bytes.data(), &object, sizeof(T));
        push.size = sizeof(T);
        return push;
    }

    /** sets[i] se enlaza como set = i. Target 0 es la pantalla. */
    void draw(RenderTargetHandle target, MeshHandle mesh, ShaderHandle shader,
              const std::vector<ResourceSetHandle>& sets = {}, const PushData& push = {});
    void endFrame();
    void discardFrame() { queues.clear(); }

private:
    void setUniformData(const Handle<UniformBuffer>& h, const void* data, size_t offset, size_t size);
    void createUniform(const Handle<UniformBuffer>& handle, size_t size);
    void writeUniformArray(const Handle<UniformArray>& handle, const void* data, size_t offset, size_t size);
    uint32_t createUniformArray(size_t elementsCount, size_t elementSize);

    struct DrawCommand {
        ShaderHandle shader;
        MeshHandle mesh;
        std::vector<ResourceSetHandle> sets;
        PushData push;
    };

    std::unique_ptr<VulkanRenderer> vkRenderer;   // el primero: se destruye el último
    uint32_t meshesCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<Mesh>> meshes;
    uint32_t vertexLayoutsCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<VertexLayout>> vertexLayouts;
    uint32_t resourceLayoutsCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<ResourceLayout>> resourceLayouts;
    uint32_t resourceSetsCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<ResourceSet>> resourceSets;
    uint32_t shadersCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<Shader>> shaders;
    std::unordered_map<uint32_t, std::unique_ptr<RenderTarget>> targets;
    uint32_t uniformsCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<UniformBuffer>> uniforms;
    uint32_t uniformsArrayCount = 0;
    std::unordered_map<uint32_t, UniformArray> uniformArrays;
    uint32_t shaderStagesCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<ShaderStage>> shaderStages;
    std::unordered_map<uint32_t, std::vector<DrawCommand>> queues;
};
#endif
