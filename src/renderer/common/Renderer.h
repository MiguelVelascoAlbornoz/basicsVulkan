//
// Created by Miguel on 21/12/2026.
//

#ifndef BASICSVULKAN_RENDERER_H
#define BASICSVULKAN_RENDERER_H
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>
#include "UniformHandle.h"
#include "DataType.h"
#include "../VertexLayout.h"
#include "GraphicShaderSettings.h"
#include "ResourceBinding.h"
#include "Image.h"
#include "RenderTargetSettings.h"
#include "SamplerSettings.h"
#include "UniformArrayHandle.h"


class ResourceLayout;
class VulkanImage;
struct ImageData;
enum class TargetImage;
class OffscreenTarget;
class ShaderModule;
class UniformBuffer;
class RenderTarget;
class Shader;
class VulkanRenderer;
class Mesh;
class SamplerCache;
class ShaderStage;
// Handles: identificadores que la app recibe al registrar un recurso.
// La app nunca toca objetos Vulkan, solo guarda estos números.
using MeshHandle   = Handle<Mesh>;
using ShaderHandle = Handle<Shader>;
using VertexLayoutHandle = Handle<VertexLayout>;
using RenderTargetHandle = Handle<RenderTarget>;
using ShaderStageHandle = Handle<ShaderStage>;
using TextureHandle = Handle<class Image>;




/**
 * @brief Datos de un mesh antes de subirlo a la GPU.
 *
 * vertices: bytes crudos, un vértice detrás de otro según el layout.
 * indices:  qué vértices forman cada primitiva. Exemplo:
 *  Vertice (V:verticeID) A:0 B:1 C:2 D:3 formam um quadrado, porem o quadrado pode dividirse em triangulos. A forma de representar quais vertices juntam-se para formar um triangulo sao os indices, a sequencia 0 1 2, significa que os vertices A B C formam um triangulo
 * layout:   handle devuelto por registerVertexLayout().
 */
struct MeshData {
    std::span<const std::byte> vertices;
    std::span<const uint32_t> indices;
};

struct UniformArray
{
    size_t elementsSize;
    size_t elementsCount;
    std::unique_ptr<UniformBuffer> buffer;
};
struct PushData {
    std::array<std::byte, 128> bytes{};
    uint32_t size = 0;
};

/**
 * @brief Interfaz de alto nivel: la app registra recursos y pide dibujos.
 *
 * Uso previsto:
 *   Renderer renderer(hwnd, hinstance);
 *   // Una sola vez:
 *   auto layout = renderer.registerVertexLayout(tipoPos, tipoNormal); // valores de DataType
 *   MeshData data{vertices, indices, layout};
 *   auto mesh   = renderer.registerMesh(&data);
 *   auto shader = renderer.registerShaderFromSrc(carpeta, nombre, layout);
 *   // En cada frame:
 *   renderer.draw(0, mesh, shader);   // 0 = pantalla (swapchain)
 *   renderer.endFrame();              // graba, envía y presenta
 *
 * Estado actual: draw() y endFrame() están en la sección private,
 * así que la app todavía no puede llamarlos.
 */
class Renderer
{
public:
    RenderTargetHandle getScreenRenderTarget() {return 0;}
    Renderer(void* windowHandle, void* windowInstance);
    /**
     * @brief Sube un mesh a la GPU.
     * @param data Vértices, índices y layout. El layout debe estar registrado.
     * @return Handle para usar en draw().
     * @throws std::invalid_argument si el layout no existe o los bytes no son
     *         múltiplo del tamaño de un vértice.
     */
    MeshHandle registerMesh(MeshData& data,Handle<VertexLayout> vertexLayoutHandle);
    TextureHandle registerTexture(const ImageData& data);
    /**
     * Util para la creacion de los shaders y de los mesh, ambos utilizam um VertexLayout
     * @param args Deve ser un DataType.
     * @param DataTypes como argumentos, un layout de un vertice no es mas que la lista que contiene los tipos de datos y el orden en el que se lee un vertice
     * */
    // Nota: la definición está en Renderer.cpp; al ser un template, usarlo
    // desde otro archivo dará error de enlace.
    // Guarda la lista de tipos de un vértice, en el orden en que se leen.
    template <typename... Args>
     requires (std::same_as<Args, DataType> && ...)
    Handle<VertexLayout> registerVertexLayout(Args... args)
    {
        Handle<VertexLayout> handle = vertexLayoutsCount;
        auto types = std::vector<DataType>{args...};
        if (types.size() == 0) throw std::invalid_argument("VertexLayout tiene que contener al menos un elemento");
        std::unique_ptr<VertexLayout> newVertexLayout = std::make_unique<VertexLayout>(   types  );

        vertexLayoutsCount++;

        vertexLayouts.emplace(handle.id,std::move(newVertexLayout));
        return handle;
    }
    /**
    * @tparam T Fields de Uniform. Para fields que son structs el usuario DEVE garantizar que el struct esta alieneado con STD140, esto significa que
    * el offset de cada campo del struct deve ser multiplo del align del tipo de ese campo.   */
    template<typename T>
    UniformArrayHandle<T> registerUniformArray(size_t count)
    {
        static_assert(sizeof(T) % 16 == 0, "std140: cada elemento del array debe medir un multiplo de 16 bytes");
        return UniformArrayHandle<T>(createUniformArray(count, sizeof(T)));
    }

    int getScreenWidth() const;
    int getScreenHeight() const;

    /**
    * @tparam T Fields de Uniform. Para fields que son structs el usuario DEVE garantizar que el struct esta alieneado con STD140, esto significa que
    * el offset de cada campo del struct deve ser multiplo del align del tipo de ese campo.   */
    template<typename... T>
    UniformHandle<T...> registerUniformBuffer()
    {
        static_assert(sizeof...(T) > 0);
        UniformHandle<T...> handle(uniformsCount);
        registerUniformBuffer(handle, handle.getSize());
        uniformsCount++;
        return (handle);
    }

    ShaderStageHandle registerShaderStage(const ShaderStageDesc& desc);
    void discardFrame() { queues.clear(); }
    /**
     * Escreve no UniformArray inteiro
     */
    template<typename T,size_t N>
    void setUniformArray(UniformArrayHandle<T>& arrayHandle, const T (&array)[N])
    {
        writeUniformArray(static_cast<Handle<UniformArray>&>(arrayHandle),&array,0,N*sizeof(T));
    };
    template<typename T>
    void setUniformArrayElement(UniformArrayHandle<T>& handle, size_t index,
                                const T& value)
    {
        writeUniformArray(handle, &value, index*sizeof(T), sizeof(T));
    }

    template<typename T>
    PushData toPushData(const T& object)
    {
        static_assert(std::is_trivially_copyable_v<T>, "El tipo no se puede copiar byte a byte");
        static_assert(sizeof(T) <= 128, "El objeto no cabe en los 128 bytes");
        static_assert(sizeof(T) % 4 == 0, "El tamaño de una push constant debe ser multiplo de 4");

        PushData push;   // bytes empieza a cero
        std::memcpy(push.bytes.data(), &object, sizeof(T));
        push.size = sizeof(T);
        return push;
    }
    void resizeRenderTarget(RenderTargetHandle& renderTarget, int width, int height);
    /**
     *
     * @tparam Field Índice del fields a modificar
     * @tparam T Tipo del field a modificar
     * @param handle Handle del uniform a modificar
     * @param data Valor a poner
     */
    template<size_t Field, typename... T,typename S>
    void setUniformField(UniformHandle<T...> handle,const S& data)
    {
        if constexpr (Field >= sizeof...(T)) {
            static_assert(Field < sizeof...(T),
                "setUniformField: ese field no existe en este uniform (los indices empiezan en 0)");
        } else {
            using Expected = std::tuple_element_t<Field, std::tuple<T...>>;
            [[maybe_unused]] CheckUniformFieldType< Expected, std::remove_cvref_t<S>> check;
            setUniformData(handle, &data, handle.getOffset(Field), sizeof(S));
        }
    }


    ~Renderer();
    RenderTargetHandle registerRenderTarget(const RenderTargetSettings& desc);
    void endFrame();
    /**
    * @brief Apunta un pedido de dibujo; no graba nada en Vulkan.
    * @param target Destino. 0 es siempre la pantalla.
    * @param sets
    */
    void draw(RenderTargetHandle target, MeshHandle mesh, ShaderHandle shader, const std::vector<ResourceSetHandle>& sets, const
              PushData& push = {});
    ShaderHandle registerShader(Handle<VertexLayout>& vertexLayout, GraphicShaderSettings settings, std::vector<ShaderStageHandle>& stagesHandle);
    ResourceLayoutHandle registerResourceLayout(const std::vector<ResourceBinding>& bindings);
    ResourceSetHandle registerResourceSet(ResourceLayoutHandle layout);

    void linkUniform(ResourceSetHandle& set, uint32_t binding, const Handle<UniformBuffer>& uniform);
    void linkUniform(ResourceSetHandle& set, uint32_t binding, const Handle<UniformArray>& uniform);
    /**
     * @param renderTarget Render target from where you get the image,put null for screen renderer

     */
    void linkTexture(ResourceSetHandle&, uint32_t binding, RenderTargetHandle* renderTarget, SamplerSettings& sampler, TargetImage
                     targetImage);
    void linkTexture(ResourceSetHandle&, uint32_t binding, TextureHandle& texture, SamplerSettings& sampler, ImageState state
    );
    void setClearColor(RenderTargetHandle target, float r, float g, float b, float a = 1.0f);
    void setTextureState(TextureHandle image,ImageState state);
private:
    // Renderer.h, dentro de class Renderer
    friend struct VulkanInterop;
    /**
     * Crea el UniformBuffer de vulkan y lo registra en el hashMap del renderer
     */
    void setUniformData(const Handle<UniformBuffer>& h, const void* data,size_t offset, size_t size);
    void registerUniformBuffer(Handle<UniformBuffer>& handle, size_t uniformBufferSize);

    /**
     * @param offset offset where write starts in bytes
     * @param size size of struct to write in bytes
     */
    void writeUniformArray(Handle<UniformArray>& arrayHandle, const void* array,size_t offset, size_t size);
    uint32_t createUniformArray(size_t elementsCount, size_t elementSize);
    //void writeRaw(UniformBufferHandle h, const void* src, size_t size);
    //void writeField(UniformBufferHandle h, size_t index, DataType type, const void* src, size_t size);

    std::unique_ptr<VulkanRenderer> vkRenderer;
    /** @brief Un pedido de dibujo pendiente, todavía en handles. */
    struct DrawCommand
    {
        ShaderHandle shader;
        MeshHandle mesh;
        PushData push;
        std::vector<ResourceSetHandle> sets;
    };

    /** @brief Traduce las colas a PassData y manda el frame a VulkanRenderer. */
    // Recursos registrados (handle -> objeto) y contadores para el siguiente handle.
    // Los miembros se destruyen en orden inverso al que se declaran.
    uint32_t meshesCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<Mesh>> meshes;
    uint32_t vertexLayoutsCount = 0;
    std::unordered_map<uint32_t,  std::unique_ptr<VertexLayout>> vertexLayouts;
    uint32_t shadersCount = 0;
    std::unordered_map<uint32_t,  std::unique_ptr<Shader>> shaders;
    uint32_t targetsCount = 1;
    std::unordered_map<uint32_t,  std::unique_ptr<RenderTarget>> targets;
    uint32_t uniformsCount = 0;
    std::unordered_map<uint32_t,  std::unique_ptr<UniformBuffer>> uniforms;
    uint32_t uniformsArrayCount = 0;
    std::unordered_map<uint32_t,  UniformArray> uniformArrays;
    uint32_t shaderStagesCount = 0;
    uint32_t uniformStagesCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<ShaderStage>> shaderStages;
    // Pedidos pendientes del frame, agrupados por destino.
    std::unordered_map<uint32_t, std::vector<DrawCommand>> queues;
    uint32_t resourceSetsCount = 0;
    uint32_t resourceLayoutsCount = 0;
    std::unordered_map<uint32_t,std::unique_ptr<ResourceLayout>> resourceLayouts;
    std::unordered_map<uint32_t, std::unique_ptr<ResourceSet>> resourceSets;
    std::unique_ptr<SamplerCache> samplerCache;
    uint32_t texturesCount = 0;
    std::unordered_map<uint32_t,std::unique_ptr<VulkanImage>> textures;
    struct TargetLink {
        RenderTargetHandle renderTarget;
        TargetImage image;
        SamplerSettings sampler;
    };
    std::map<std::pair<uint32_t, uint32_t>, TargetLink> targetLinks;//{binding,set},targetID
};


#endif //BASICSVULKAN_RENDERER_H