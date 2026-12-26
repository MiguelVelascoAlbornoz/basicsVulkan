
// common/VertexLayout.h
#pragma once
#include <cstdint>
#include <vector>
#include "common/DataType.h"
#include "common/Handle.h"

class VertexLayout {
public:
    VertexLayout(std::vector<DataType>& layout)
    {
        for (DataType data : layout)
        {
            stride += getDataTypeSize(data);
        }
        attributes = std::move(layout);
    }
    uint32_t getStride() const {return stride;}
    const std::vector<DataType>& getAttributes() const {return attributes;}
private:
    std::vector<DataType> attributes;
    uint32_t stride = 0;
};