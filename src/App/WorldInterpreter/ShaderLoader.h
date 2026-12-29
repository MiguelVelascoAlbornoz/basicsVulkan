//
// Created by migue on 26/12/2026.
//

#ifndef BASICSVULKAN_SHADERLOADER_H
#define BASICSVULKAN_SHADERLOADER_H

#include <string>
#include <filesystem>

class ShaderLoader
{
public:
    static std::string readFile(const std::filesystem::path& path);
};


#endif //BASICSVULKAN_SHADERLOADER_H
