//
// Created by migue on 26/12/2026.
//

#ifndef BASICSVULKAN_SHADERSTAGE_H
#define BASICSVULKAN_SHADERSTAGE_H
#include <filesystem>
#include <memory>
#include <vector>


#include "vulkan/vulkan_core.h"

#include <filesystem>

class VulkanDevice;
class ShaderModule;
struct ShaderStageDesc;

class ShaderStage
{
public:
    ShaderStage(const VulkanDevice * device,ShaderStageDesc const& desc);
    static std::vector<char> compileShader(const std::string& srcCode, const std::vector<std::string>& macrosValues,
                                    const std::vector<std::string>& macrosNames,
                                    const std::filesystem::path& includes, const std::string& stage);
    const std::string& getEntry() const {return entry;}
     VkShaderStageFlagBits getStage() const {return stage;}
     const ShaderModule& getModule() const {return *module.get();}
private:
        VkShaderStageFlagBits stage;
        std::shared_ptr<ShaderModule> module;   // RAII
        std::vector<std::string> shaderMacros;
        std::string entry = "main";
        std::filesystem::path includesPath = std::filesystem::path("assets/shaders");

};


#endif //BASICSVULKAN_SHADERSTAGE_H
