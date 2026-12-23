//
// Created by Miguel on 23/12/2026.
//
/*
#ifndef BASICSVULKAN_UNIFORM_H
#define BASICSVULKAN_UNIFORM_H
#include <memory>

#include "common/DataType.h"
class UniformBuffer;
class VulkanDevice;


//Construir uma clase para cada sequencia de tipos diferentes

class UniformBase
{

private:
    /*template <typename S>
    struct Field
    {
        size_t offset;
    };

    std::array<Field<S>,sizeof...(D)> fields;   // Expande um field por cada tipo de D, o sea, si D consiste en {int,float,string} esto se expande a un tuple de 3 fields tuple<Field<int>,Field<float>,Field<string>>
    size_t elementSize, count;
    void write(void* data, size_t offset, size_t size);*/
/*
    std::unique_ptr<UniformBuffer> buffer;
    size_t alignUp(size_t value, size_t alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}
public:


    /**
     * This way allows Uniform having an easier use only by selection fields without having to create a struct. By this way is not possible to have an array Uniform
     * This way also creates an fields uniform but even more easy way, just by the class templates
     */
    //Uniform(VulkanDevice* device);

        /**
        * Uniforms created by this via only have one field, and that field is type Struct, so, calling setField will cause an exception
         */
   /* Uniform(VulkanDevice* device,size_t elementSize , size_t count = 0);


    template <typename T>
    void setData(const T& value,size_t elementIndex = 0){};
};
template <typename... D>
class Uniform : UniformBase
{
    static_assert(sizeof...(D) > 0, "Uniform necesita al menos un campo");
private:

public:

  Uniform must have atleast one field

    template <typename T>
    void setField(size_t index, const T& value) {

        const Field<T>& f = fields.get(index);                // en ejecución

        write(&value, fields[index].offset, sizeof(T));
    }
};
*/

//#endif //BASICSVULKAN_UNIFORM_H
