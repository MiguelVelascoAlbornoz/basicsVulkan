#pragma once
#include <vector>
#include <stdexcept>
#include <string>
#include <glm/glm.hpp>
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
    Mat4,
    Struct
};
template <typename T> struct DataTypeOf;   // sin definir: tipo no soportado = no compila

template <> struct DataTypeOf<float>         { static constexpr DataType value = DataType::Float32; };
template <> struct DataTypeOf<std::int32_t>  { static constexpr DataType value = DataType::Int32; };
template <> struct DataTypeOf<std::uint32_t> { static constexpr DataType value = DataType::UInt32; };
template <> struct DataTypeOf<std::int16_t>  { static constexpr DataType value = DataType::Int16; };
template <> struct DataTypeOf<std::uint16_t> { static constexpr DataType value = DataType::UInt16; };
template <> struct DataTypeOf<std::uint64_t> { static constexpr DataType value = DataType::UInt64; };
template <> struct DataTypeOf<std::int8_t>   { static constexpr DataType value = DataType::Int8; };
template <> struct DataTypeOf<std::uint8_t>  { static constexpr DataType value = DataType::UInt8; };
template <> struct DataTypeOf<glm::vec3>     { static constexpr DataType value = DataType::Vec3; };
template <> struct DataTypeOf<glm::vec4>     { static constexpr DataType value = DataType::Vec4; };
template <> struct DataTypeOf<glm::mat4>     { static constexpr DataType value = DataType::Mat4; };
template<typename T>
struct DataTypeOf {
    static_assert(std::is_class_v<T> && std::is_trivially_copyable_v<T>,
        "Std140: tipo no soportado en un uniform");
    static_assert(sizeof(T) % 16 == 0,
        "Std140: el tamaño del struct debe ser multiplo de 16, revisa el padding (alignas(16))");
    static constexpr DataType value = DataType::Struct;
};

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
    default:
        throw std::invalid_argument("Unknown DataType");
    }
}
inline uint32_t getStd140Alignment(const DataType type)
{
    switch (type)
    {
    case DataType::Float32:
    case DataType::Int32:
    case DataType::UInt32:
        return 4;

    case DataType::Int16:
    case DataType::UInt16:
        return 2;

    case DataType::UInt64:
        return 8;

    case DataType::Int8:
    case DataType::UInt8:
        return 1;

    case DataType::Vec2:
        return 8;

    case DataType::Vec3:
    case DataType::Vec4:
    case DataType::Mat4:
        return 16;
    default:
        throw std::invalid_argument("Unknown DataType");
    }


}
inline std::string toString(DataType type)
{
    switch (type)
    {
    case DataType::Float32: return "Float32";
    case DataType::Int32:   return "Int32";
    case DataType::UInt32:  return "UInt32";
    case DataType::Int16:   return "Int16";
    case DataType::UInt16:  return "UInt16";
    case DataType::UInt64:  return "UInt64";
    case DataType::Int8:    return "Int8";
    case DataType::UInt8:   return "UInt8";
    case DataType::Vec2:    return "Vec2";
    case DataType::Vec3:    return "Vec3";
    case DataType::Vec4:    return "Vec4";
    case DataType::Mat4:    return "Mat4";
    case DataType::Struct:  return "Struct";
    default:
        throw std::invalid_argument("Unknown DataType");
    }

    return "Unknown";
}