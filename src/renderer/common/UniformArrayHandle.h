//
// Created by migue on 26/12/2026.
//

#ifndef BASICSVULKAN_UNIFORMARRAYHANDLE_H
#define BASICSVULKAN_UNIFORMARRAYHANDLE_H
#include "Handle.h"

struct UniformArray;   // declarar antes

template <typename... T>
class UniformArrayHandle  : public Handle<UniformArray>
{
public:
    UniformArrayHandle() = default;
private:
    friend class Renderer;
    explicit UniformArrayHandle(uint32_t id) : Handle<UniformArray>(id) {}
};


#endif //BASICSVULKAN_UNIFORMARRAYHANDLE_H
