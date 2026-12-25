//
// Created by migue on 25/12/2026.
//

#ifndef BASICSVULKAN_VERTEXLAYOUTHANDLE_H
#define BASICSVULKAN_VERTEXLAYOUTHANDLE_H
#include "Handle.h"

class Renderer;

typedef std::vector<size_t> VertexLayout; //Vetor de que contem o sizeof de cada field
template <typename ... Types>
class VertexLayoutHandle : Handle<VertexLayout>
{
    private:
    friend class Renderer;
    VertexLayoutHandle(const uint32_t id) : Handle<VertexLayout>(id)
    {
        ( (stride+=sizeof(Types)),...);
    };
    size_t stride = 0;
};


#endif //BASICSVULKAN_VERTEXLAYOUTHANDLE_H
