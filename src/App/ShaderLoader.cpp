//
// Created by migue on 26/12/2026.
//

#include "ShaderLoader.h"

#include <fstream>


// Lee un archivo completo en un string.
std::string ShaderLoader::readFile(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file)
        throw std::runtime_error("Could not open file: " + path.string());

    const auto size = file.tellg();

    if (size < 0)
        throw std::runtime_error("Could not determine file size");

    std::string buffer(size, '\0');

    file.seekg(0, std::ios::beg);

    if (!file.read(buffer.data(), size))
        throw std::runtime_error("Could not read file: " + path.string());

    return (buffer);
}