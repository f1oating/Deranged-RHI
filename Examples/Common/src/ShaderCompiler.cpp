//
// Created by alan on 12/08/2026.
//

#include "ShaderCompiler.h"

#include <cstdio>
#include <cstring>

#ifdef RENDERING_BACKEND_DX12
#define PROFILE "sm_6_0"
#define FORMAT SLANG_DXIL
#else
#define PROFILE "spirv_1_5"
#define FORMAT SLANG_SPIRV
#endif

slang::IGlobalSession* ShaderCompiler::m_GlobalSession = nullptr;

void ShaderCompiler::Init() {
    slang::createGlobalSession(&m_GlobalSession);
}

void ShaderCompiler::Shutdown() {
    if (m_GlobalSession) {
        m_GlobalSession->release();
    }
}

std::vector<uint8_t> ShaderCompiler::CompileShader(const char* path) {
    slang::TargetDesc targetDesc = {
        .format = FORMAT,
        .profile = m_GlobalSession->findProfile(PROFILE)
    };

    slang::PreprocessorMacroDesc macros[] = {
        #ifndef WIN32
        { "VULKAN", "1" },
        #endif
        { "TEST", "1" },
    };

    const char* paths[] = {
        "shaders"
    };

    slang::CompilerOptionEntry optimizationOption{};
    optimizationOption.name = slang::CompilerOptionName::Optimization;
    optimizationOption.value = { .intValue0 = SLANG_OPTIMIZATION_LEVEL_NONE };

    slang::CompilerOptionEntry matrixLayoutColumnOption{};
    matrixLayoutColumnOption.name = slang::CompilerOptionName::MatrixLayoutColumn;
    matrixLayoutColumnOption.value = { .intValue0 = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR };

    slang::CompilerOptionEntry compilerOptions[] = {
        optimizationOption,
        matrixLayoutColumnOption
    };

    slang::SessionDesc sessionDesc = {
        .targets = &targetDesc,
        .targetCount = 1,
        .searchPaths = paths,
        .searchPathCount = sizeof(paths) / sizeof(char*),
        .preprocessorMacros = macros,
        .preprocessorMacroCount = sizeof(macros) / sizeof(slang::PreprocessorMacroDesc),
        .compilerOptionEntries = compilerOptions,
        .compilerOptionEntryCount = sizeof(compilerOptions) / sizeof(slang::CompilerOptionEntry)
    };

    slang::ISession* session = nullptr;
    m_GlobalSession->createSession(sessionDesc, &session);

    slang::IModule* module;
    {
        slang::IBlob* diagnosticBlob = nullptr;
        module = session->loadModule(path, &diagnosticBlob);
        if (diagnosticBlob) {
            printf("%s\n", (const char*)diagnosticBlob->getBufferPointer());
            diagnosticBlob->release();
        }
    }

    slang::IEntryPoint* entryPoint = nullptr;
    module->findEntryPointByName("main", &entryPoint);

    slang::IComponentType* componentTypes[] = {
        module, entryPoint
    };
    slang::IComponentType* composedProgram = nullptr;
    {
        slang::IBlob* diagnosticBlob = nullptr;
        session->createCompositeComponentType(componentTypes, 2, &composedProgram, &diagnosticBlob);
        if (diagnosticBlob) {
            printf("%s\n", (const char*)diagnosticBlob->getBufferPointer());
            diagnosticBlob->release();
        }
    }

    slang::IComponentType* linkedProgram = nullptr;
    composedProgram->link(&linkedProgram, nullptr);

    slang::IBlob* spirv = nullptr;
    {
        slang::IBlob* diagnosticBlob = nullptr;
        linkedProgram->getEntryPointCode(0, 0, &spirv, &diagnosticBlob);
        if (diagnosticBlob) {
            const char* d = (const char*)diagnosticBlob->getBufferPointer();
            printf("%s\n", (const char*)diagnosticBlob->getBufferPointer());
            diagnosticBlob->release();
        }
    }

    std::vector<uint8_t> output;
    output.resize(spirv->getBufferSize());
    memcpy(output.data(), spirv->getBufferPointer(), output.size());

    spirv->release();
    linkedProgram->release();
    composedProgram->release();
    entryPoint->release();
    module->release();

    return output;
}