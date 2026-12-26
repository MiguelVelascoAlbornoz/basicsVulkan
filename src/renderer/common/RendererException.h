#pragma once
#include <stdexcept>

class RendererException : public std::runtime_error {
public:
    RendererException(std::string const& message) : std::runtime_error(message) {};

};

// El renderer sigue válido: se puede continuar.
class RecoverableError : public RendererException {
public:
    RecoverableError(std::string const& message) : RendererException(message) {};
};

// Argumentos o estado inválidos pasados por el usuario.
class UsageError : public RecoverableError {
public:
    UsageError(std::string const& message) : RecoverableError(message) {};
};

// Estado desconocido: hay que cerrar.
class FatalError : public RendererException {
public:
    FatalError(std::string const& message) : RendererException(message) {};
};