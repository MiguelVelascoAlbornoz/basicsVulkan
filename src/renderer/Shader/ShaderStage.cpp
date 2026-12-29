//
// Created by migue on 26/12/2026.
//
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "ShaderStage.h"
#include "../VulkanRenderer/VulkanConversions.h"
#include "../VulkanRenderer/VulkanDevice.h"
#include <windows.h>
#include "../VulkanRenderer/ShaderCompileException.h"
#include "../VulkanRenderer/ShaderModule.h"
#include <thread>

ShaderStage::ShaderStage(const VulkanDevice* device, ShaderStageDesc const& desc)
{
    stage  = toVk(desc.type);
    std::vector<std::string> macrosValues;
    std::vector<std::string> macrosNames;
    for (auto [name, value] : desc.macros)
    {
        macrosValues.push_back(value);
        macrosNames.push_back(name);
    }
    std::string stageName = toGlslStage(desc.type);
    module = std::make_shared<ShaderModule>(device->getDevice(), compileShader(desc.src,macrosValues,macrosNames, desc.includePath,stageName));
    entry  = std::move(desc.entry);
}
std::vector<char> ShaderStage::compileShader(
    const std::string& srcCode,
    const std::vector<std::string>& macrosValues,
    const std::vector<std::string>& macrosNames, const std::filesystem::path& includes, const std::string& stage)
{
#ifndef _WIN32
    throw std::runtime_error("compileShader is only available on Windows");
#else

    if (macrosValues.size() != macrosNames.size())
        throw std::invalid_argument("Macros size mismatch");

    // ---- PIPE CREATION ----

    HANDLE stdinRead = nullptr, stdinWrite = nullptr;
    HANDLE stdoutRead = nullptr, stdoutWrite = nullptr;
    HANDLE stderrRead = nullptr, stderrWrite = nullptr;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    auto closeHandle = [](HANDLE& handle)
    {
        if (handle)
        {
            CloseHandle(handle);
            handle = nullptr;
        }
    };

    auto cleanup = [&]()
    {
        closeHandle(stdinRead);
        closeHandle(stdinWrite);
        closeHandle(stdoutRead);
        closeHandle(stdoutWrite);
        closeHandle(stderrRead);
        closeHandle(stderrWrite);
    };

    if (!CreatePipe(&stdinRead, &stdinWrite, &sa, 0) ||
        !CreatePipe(&stdoutRead, &stdoutWrite, &sa, 0) ||
        !CreatePipe(&stderrRead, &stderrWrite, &sa, 0))
    {
        DWORD error = GetLastError();
        cleanup();
        throw std::runtime_error("CreatePipe failed: " + std::to_string(error));
    }

    // Parent-only handles must not be inherited.

    SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(stderrRead, HANDLE_FLAG_INHERIT, 0);

    // ---- COMMAND CREATION ----
    //std::filesystem::path includesAbsolute = (std::filesystem::absolute(includes).lexically_normal());
    std::string command = "glslc -fshader-stage="+stage+" -I \""+includes.string()+"\" - -o -";

    for (size_t i = 0; i < macrosNames.size(); ++i)
    {
        command += " -D" + macrosNames[i] + "=" + macrosValues[i];
    }

    // CreateProcess requires a mutable command-line buffer.

    std::vector<char> cmd(command.begin(), command.end());
    cmd.push_back('\0');

    // ---- PROCESS CREATION ----

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;

    si.hStdInput = stdinRead;
    si.hStdOutput = stdoutWrite;
    si.hStdError = stderrWrite;

    PROCESS_INFORMATION pi{};

    BOOL success = CreateProcessA(
        nullptr,
        cmd.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    if (!success)
    {
        DWORD error = GetLastError();
        cleanup();
        throw std::runtime_error("CreateProcess failed: " + std::to_string(error));
    }

    // Parent no longer needs the child's pipe ends.

    closeHandle(stdinRead);
    closeHandle(stdoutWrite);
    closeHandle(stderrWrite);

    // ---- STREAM COLLECTION ----

    std::vector<char> code;
    std::vector<char> errors;

    // Read stdout and stderr concurrently.

    auto readPipe = [](HANDLE pipe, std::vector<char>& output)
    {
        char buffer[4096];
        DWORD bytesRead;

        while (ReadFile(pipe, buffer, sizeof(buffer), &bytesRead, nullptr)
               && bytesRead > 0)
        {
            output.insert(output.end(), buffer, buffer + bytesRead);
        }
    };

    std::thread stdoutThread(readPipe, stdoutRead, std::ref(code));
    std::thread stderrThread(readPipe, stderrRead, std::ref(errors));

    // Write GLSL source to stdin concurrently.

    std::thread stdinThread([&]()
    {
        size_t offset = 0;

        while (offset < srcCode.size())
        {
            DWORD written = 0;

            DWORD chunk = static_cast<DWORD>(
                std::min(srcCode.size() - offset,
                         static_cast<size_t>(MAXDWORD))
            );

            if (!WriteFile(stdinWrite, srcCode.data() + offset,
                           chunk, &written, nullptr) || written == 0)
                break;

            offset += written;
        }

        // Closing stdin sends EOF to glslc.
        closeHandle(stdinWrite);
    });

    // Wait for all streams to finish.

    stdinThread.join();
    stdoutThread.join();
    stderrThread.join();

    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitCode = 0;
    GetExitCodeProcess(pi.hProcess, &exitCode);

    // ---- CLEANUP ----

    cleanup();

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if (exitCode != 0)
    {
        throw ShaderCompileException(
            "glslc compilation failed:\n" +
            std::string(errors.begin(), errors.end()),srcCode
        );
    }

    return code;

#endif
}

