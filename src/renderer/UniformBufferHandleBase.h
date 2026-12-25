//
// Created by Miguel on 24/12/2026.
//

#ifndef BASICSVULKAN_UNIFORMBUFFERHANDLEBASE_H
#define BASICSVULKAN_UNIFORMBUFFERHANDLEBASE_H
#include <cstdint>
#include <functional>


class UniformBufferHandleBase
{
public:
    virtual ~UniformBufferHandleBase() = default;
    UniformBufferHandleBase(const uint32_t handle) : handle(handle){}

    bool operator==(const UniformBufferHandleBase& other) const {
        return handle == other.handle;
    }


    uint32_t hash() const {return std::hash<uint32_t>{}(handle);}
    virtual size_t getSize() const = 0;
private:
    const uint32_t handle;
};

template<>
struct std::hash<UniformBufferHandleBase>
{
    size_t operator()(const UniformBufferHandleBase& obj) const
    {
        return obj.hash();
    }
};
#endif //BASICSVULKAN_UNIFORMBUFFERHANDLEBASE_H
