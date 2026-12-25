//
// Created by Miguel on 24/12/2026.
//

#ifndef BASICSVULKAN_UNIFFORMBUFFERHANDLE_H
#define BASICSVULKAN_UNIFFORMBUFFERHANDLE_H
#include "Handle.h"
#include "DataType.h"
class UniformBuffer;

template<typename Expected, typename Received>
struct CheckUniformFieldType {
    static_assert(std::is_same_v<Expected, Received>,
        "setUniformField: el tipo del valor no coincide con el del field (mira Expected y Received)");
};
/**
*
* @tparam Fields Fields del Uniform. Para el caso de los fields que son un struct el usuario deve garantizar que el tamaño del struct sea multiplo de 16
*/
template<typename...Fields>
class UniformHandle : public Handle<UniformBuffer>
{
public:
    UniformHandle(const uint32_t handle) : Handle(handle)
    {
        size_t currentOffset = 0;
        size_t index = 0;

        ((
    currentOffset = alignUp(currentOffset,
        DataTypeOf<Fields>::value == DataType::Struct
            ? size_t{16}
            : getStd140Alignment(DataTypeOf<Fields>::value)),
    offsets[index++] = currentOffset,
    currentOffset += DataTypeOf<Fields>::value == DataType::Struct
        ? alignUp(sizeof(Fields), 16)
        : sizeof(Fields)
), ...);
        size = alignUp(currentOffset, 16);
    }

    size_t getSize() const  {return size;}
    size_t getOffset(size_t fieldIndex) const {return offsets[fieldIndex];}

private:
    constexpr size_t alignUp(const size_t value, const size_t alignment) const
    {
        return (value + alignment - 1) / alignment * alignment;
    }
    std::array<size_t, sizeof...(Fields)> offsets;
    size_t size;
};


#endif
