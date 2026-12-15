file(GLOB_RECURSE SOURCES
    src/*.cpp
)

include(FetchContent)

if(WIN32)
    set(ASSIMP_TARGET_PROPERTIES
        IMPORTED_IMPLIB ${PROJECT_SOURCE_DIR}/ThirdParty/Assimp/win/lib/x64/assimp-vc145-mt.lib
    )
else()
    set(ASSIMP_TARGET_PROPERTIES
        IMPORTED_LOCATION ${PROJECT_SOURCE_DIR}/ThirdParty/Assimp/linux/bin/x64/libassimp.so.6
    )
endif()

if(WIN32)
    set(SLANG_URL https://github.com/shader-slang/slang/releases/download/v2026.14.1/slang-2026.14.1-windows-x86_64.zip)
    set(SLANG_TARGET_PROPERTIES
        IMPORTED_IMPLIB ${CMAKE_BINARY_DIR}/slang/lib/slang.lib
    )
else()
    set(SLANG_URL https://github.com/shader-slang/slang/releases/download/v2026.14.1/slang-2026.14.1-linux-x86_64.zip)
    set(SLANG_TARGET_PROPERTIES
        IMPORTED_LOCATION ${CMAKE_BINARY_DIR}/slang/lib/libslang.so
    )
endif()

FetchContent_Declare(
    slang
    URL ${SLANG_URL}
    SOURCE_DIR ${CMAKE_BINARY_DIR}/slang
)

FetchContent_Declare(
    glm
    URL https://github.com/g-truc/glm/archive/refs/tags/1.0.3.zip
    SOURCE_DIR ${CMAKE_BINARY_DIR}/glm
)

FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/releases/download/3.5.1/glfw-3.5.1.zip
    SOURCE_DIR ${CMAKE_BINARY_DIR}/glfw
)

FetchContent_MakeAvailable(slang glm glfw)

add_library(slang SHARED IMPORTED)
set_target_properties(slang PROPERTIES
    ${SLANG_TARGET_PROPERTIES}
)
target_include_directories(slang INTERFACE ${CMAKE_BINARY_DIR}/slang/include)

add_library(assimp SHARED IMPORTED)
set_target_properties(assimp PROPERTIES
        ${ASSIMP_TARGET_PROPERTIES}
)
target_include_directories(assimp INTERFACE ${PROJECT_SOURCE_DIR}/ThirdParty/Assimp/include)

if(WIN32)
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${PROJECT_SOURCE_DIR}/ThirdParty/Assimp/win/bin/x64/assimp-vc145-mt.dll ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    )
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_BINARY_DIR}/slang/bin/slang.dll ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_BINARY_DIR}/slang/bin/slang-compiler.dll ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    )
endif()

add_library(Common STATIC ${SOURCES})

target_include_directories(Common
    PUBLIC
        include
    PRIVATE
        src
)

target_compile_definitions(Common
    PRIVATE
        #$<$<PLATFORM_ID:Windows>:RENDERING_BACKEND_DX12>
)

target_link_libraries(Common
    PUBLIC
        RHI
        assimp
        slang
        glm
        glfw
        $<$<PLATFORM_ID:Linux>:X11-xcb>
)