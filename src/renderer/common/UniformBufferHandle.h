//
// Created by Miguel on 24/12/2026.
//

#ifndef BASICSVULKAN_UNIFFORMBUFFERHANDLE_H
#define BASICSVULKAN_UNIFFORMBUFFERHANDLE_H
#include "../UniformBufferHandleBase.h"
#include "DataType.h"
/**
*
* @tparam T Fields de Uniform. Para fields que son structs el usuario DEVE garantizar que el struct esta align con STD140
*/
template<typename...T>
class UniformBufferHandle : public UniformBufferHandleBase
{
public:
    UniformBufferHandle(const uint32_t handle) : UniformBufferHandleBase(handle)
    {
        size_t currentOffset = 0;
        size_t index = 0;

        ((
            currentOffset = alignUp(currentOffset,getStd140Alignment(DataTypeOf<T>().value)
            ),
            offsets[index++] = currentOffset,
            currentOffset += getStd140Alignment(DataTypeOf<T>().value)
        ), ...);
        size = alignUp(currentOffset, 16);
    }

    size_t getSize() const override {return size;}
    size_t getOffset(size_t fieldIndex) {return offsets[fieldIndex];}
private:
    constexpr size_t alignUp(const size_t value, const size_t alignment)
    {
        return (value + alignment - 1) / alignment * alignment;
    }
    std::array<size_t, sizeof...(T)> offsets;
    size_t size;
};


#endif
