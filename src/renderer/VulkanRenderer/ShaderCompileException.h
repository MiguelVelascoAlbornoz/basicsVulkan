//
// Created by Miguel on 23/12/2026.
//

#ifndef BASICSVULKAN_SHADERCOMPILEEXCEPTION_H
#define BASICSVULKAN_SHADERCOMPILEEXCEPTION_H


#include <stdexcept>

#include "glm/gtc/constants.hpp"

class ShaderCompileException : public std::runtime_error
{
public:
    std::string code;
    explicit ShaderCompileException(const std::string& message, const std::string& srcCode)
        : std::runtime_error(message)
    {
        code = srcCode;
    }
    std::string getSrcCode() {return code;}
    ShaderCompileException(const ShaderCompileException& e, const std::string& name) : std::runtime_error("On shader: " + name + "\n" + e.what()) {};


};


#endif //BASICSVULKAN_SHADERCOMPILEEXCEPTION_H
