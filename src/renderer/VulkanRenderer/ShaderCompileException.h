#pragma once
#include <string>
#include "../common/RendererException.h"

class ShaderCompileException : public RecoverableError {
public:
    ShaderCompileException(const std::string& message, const std::string& srcCode)
        : RecoverableError(std::move(message)), code(srcCode) {}

    ShaderCompileException(const ShaderCompileException& e, const std::string& name)
        : RecoverableError("On shader: " + name + "\n" + e.what()), code(e.code) {}

    const std::string& getSrcCode() const { return code; }
private:
    std::string code;
};