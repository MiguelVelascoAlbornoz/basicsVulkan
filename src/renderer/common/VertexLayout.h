#pragma once
#include <vector>

enum class DataType
{
    Float32,
    Int32,
    UInt32,
    Int16,
    UInt16,
    UInt64,
    Int8,
    UInt8,
    Vec2,
    Vec3,
    Vec4,
    Mat4
};
typedef std::vector<DataType> VertexLayout;
constexpr size_t getDataTypeSize(const DataType type)
{
    switch (type)
    {
    case DataType::Float32: return 4;
    case DataType::Int32:   return 4;
    case DataType::UInt32:  return 4;
    case DataType::Int16:   return 2;
    case DataType::UInt16:  return 2;
    case DataType::UInt64:  return 8;
    case DataType::Int8:    return 1;
    case DataType::UInt8:  return 1;

    case DataType::Vec2: return 8;
    case DataType::Vec3: return 12;
    case DataType::Vec4: return 16;
    case DataType::Mat4: return 64;
    }

    return 0;
}