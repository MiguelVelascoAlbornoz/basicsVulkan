//
// Created by Miguel on 21/12/2026.
//

#ifndef BASICSVULKAN_RENDERER_H
#define BASICSVULKAN_RENDERER_H
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>
#include "../common/UniformHandle.h"
#include "DataType.h"
#include "../common/VertexLayoutHandle.h"
#include "GraphicShaderSettings.h"


class UniformBuffer;
class RenderTarget;
class Shader;
class VulkanRenderer;
class Mesh;

// Handles: identificadores que la app recibe al registrar un recurso.
// La app nunca toca objetos Vulkan, solo guarda estos números.
using MeshHandle   = Handle<Mesh>;
using ShaderHandle = Handle<Shader>;

using UniformArrayHandle = Handle<struct UniformArray>;
using RenderTargetHandle = Handle<RenderTarget>;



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
    template <typename...T>
    MeshHandle registerMesh(MeshData& data,VertexLayoutHandle<T...> vertexLayout)
    {
        if ( data.vertices.size() % vertexLayout.stride != 0) throw std::invalid_argument("Num of bytes in vertices data incongruous with a single vertex size.");
        return registerMesh(data);
    }

    /**
     * Util para la creacion de los shaders y de los mesh, ambos utilizam um VertexLayout
     * @param args Deve ser un DataType.
     * @param DataTypes como argumentos, un layout de un vertice no es mas que la lista que contiene los tipos de datos y el orden en el que se lee un vertice
     * */
    // Nota: la definición está en Renderer.cpp; al ser un template, usarlo
    // desde otro archivo dará error de enlace.
    // Guarda la lista de tipos de un vértice, en el orden en que se leen.
    template <typename ... T>
    VertexLayoutHandle<T...> registerVertexLayout()
    {
        std::vector<size_t> list;
        (list.push_back(sizeof(T)), ...);
        if (list.size() == 0) throw std::invalid_argument("VertexLayout tiene que contener al menos un elemento");
        VertexLayoutHandle<T...> handle = vertexLayoutsCount;
        vertexLayoutsCount++;
        vertexLayouts.emplace(handle.id,std::move(list));
        return handle;
    }
    //template <typename ... Args>
    /*UniformBufferHandle registerUniformBuffer(Args... args)
    {
        const std::vector<DataType> list = {args...};
        return registerUniformBuffer(list);
    }*/
    template<typename T,size_t N>
    UniformArrayHandle registerUniformArray(const T (&)[N])
    {
        static_assert(sizeof(T) % 16 == 0, "std140: cada elemento del array debe medir un multiplo de 16 bytes");
        return registerUniformArray(N,sizeof(T));
    };


    /**
    * @tparam T Fields de Uniform. Para fields que son structs el usuario DEVE garantizar que el struct esta alieneado con STD140, esto significa que
    * el offset de cada campo del struct deve ser multiplo del align del tipo de ese campo.   */
    template<typename... T>
    UniformHandle<T...> registerUniformBuffer()
    {
        UniformHandle<T...> handle(uniformsCount);
        registerUniformBuffer(handle, handle.getSize());
        uniformsCount++;
        return (handle);
    }

    //UniformBufferHandle registerUniformBuffer(const std::vector<DataType>& layout);
    void linkUniformToShader(Handle<UniformBuffer>& uniformHandle, ShaderHandle shaderHandle, uint32_t binding);
    void linkUniformArrayToShader(UniformArrayHandle uniformHandle, ShaderHandle shaderHandle, uint32_t binding);
    /**
     * Escreve no UniformArray inteiro
     */
    template<typename T,size_t N>
    void setUniformArray(const UniformArrayHandle arrayHandle, const T (&array)[N])
    {
        setUniformArray(arrayHandle,&array);
    };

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
    /**
     * Escreve em apenas um elemento do UniformArray
     */
    void setUniformArray(UniformArrayHandle arrayHandle, const void* elementValue, size_t elementIndex);

    /**
     * Esta funcion apenas crea un shader util en el ambito grafico con dos stages, el vertex y el fragment.
     * Path deve contener dos sub-directorios, frag y vert. Dentro de estos sub directorios deven estar los archivos name.vert y name.frag
     */
    // Ejemplo: src = "assets/shaders", name = "default" lee
    // src/vert/default.vert y src/frag/default.frag.
    // Devuelve el handle para draw(). Lanza si el layout no existe
    // o si no se puede leer algún archivo.
    ShaderHandle registerShaderFromSrc(const std::filesystem::path& src, std::string name, Handle<VertexLayout>& vertexLayout, GraphicShaderSettings settings
                                           = {});
    ~Renderer();
    void endFrame();
    /**
    * @brief Apunta un pedido de dibujo; no graba nada en Vulkan.
    * @param target Destino. 0 es siempre la pantalla.
    */
    void draw(RenderTargetHandle target, MeshHandle mesh, ShaderHandle shader);
private:
    MeshHandle registerMesh(MeshData& data);
    /**
     * Crea el UniformBuffer de vulkan y lo registra en el hashMap del renderer
     */
    void setUniformData(const Handle<UniformBuffer>& h, const void* data,size_t offset, size_t size);
    void registerUniformBuffer(Handle<UniformBuffer>& handle, size_t uniformBufferSize);
    void setUniformArray(const UniformArrayHandle buffer, const void* array);
    UniformArrayHandle registerUniformArray(size_t elementsCount, size_t elementSize);
    //void writeRaw(UniformBufferHandle h, const void* src, size_t size);
    //void writeField(UniformBufferHandle h, size_t index, DataType type, const void* src, size_t size);

    std::unique_ptr<VulkanRenderer> vkRenderer;
    /** @brief Un pedido de dibujo pendiente, todavía en handles. */
    struct DrawCommand
    {
        ShaderHandle shader;
        MeshHandle mesh;
    };
    /**
     * @return Devolve o número de bytes por vertice do mesh dado.
     */
    size_t calcLayoutStride(const MeshData& data);
    //size_t calcUniformSize(const std::vector<DataType>& layout);
    std::string readFile(const std::filesystem::path& path);
    /** @brief Traduce las colas a PassData y manda el frame a VulkanRenderer. */
    // Recursos registrados (handle -> objeto) y contadores para el siguiente handle.
    // Los miembros se destruyen en orden inverso al que se declaran.
    uint32_t meshesCount = 0;
    std::unordered_map<uint32_t, std::unique_ptr<Mesh>> meshes;
    uint32_t vertexLayoutsCount = 0;
    std::unordered_map<uint32_t,  VertexLayout> vertexLayouts;
    uint32_t shadersCount = 0;
    std::unordered_map<uint32_t,  std::unique_ptr<Shader>> shaders;
    uint32_t targetsCount = 0;
    std::unordered_map<uint32_t,  std::unique_ptr<RenderTarget>> targets;
    uint32_t uniformsCount = 0;
    std::unordered_map<uint32_t,  std::unique_ptr<UniformBuffer>> uniforms;
    uint32_t uniformsArrayCount = 0;
    std::unordered_map<uint32_t,  UniformArray> uniformArrays;

    // Pedidos pendientes del frame, agrupados por destino.
    std::unordered_map<uint32_t, std::vector<DrawCommand>> queues;
};



#endif //BASICSVULKAN_RENDERER_H