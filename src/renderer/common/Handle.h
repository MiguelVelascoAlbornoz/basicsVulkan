//
// Created by Miguel on 24/12/2026.
//

#ifndef BASICSVULKAN_UNIFORMBUFFERHANDLEBASE_H
#define BASICSVULKAN_UNIFORMBUFFERHANDLEBASE_H
#include <cstdint>
#include <functional>

template<class Tag>
class Handle
{
public:
    Handle(){id = -1;};
    ~Handle() = default;
    bool operator==(const Handle& other) const {
        return id == other.id;
    }


    auto operator<=>(const Handle&) const = default;
protected:

    Handle(const uint32_t handle) : id(handle){}

private:
    friend class Renderer;
    uint32_t id = invalidId;
    static constexpr uint32_t invalidId = std::numeric_limits<uint32_t>::max();

};


#endif //BASICSVULKAN_UNIFORMBUFFERHANDLEBASE_H
