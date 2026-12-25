cmake_minimum_required(VERSION 3.20)
project(moonwave C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(MWV_BUILD_TESTS "Build unit tests" ON)
option(MWV_BUILD_TOOLS "Build offline render and verification tools" ON)
option(MWV_ENABLE_SANITIZERS "Enable ASan + UBSan (Linux GCC/Clang)" OFF)
option(MWV_BUILD_WEB "Build Emscripten WebAssembly module" OFF)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Werror)
    if (MWV_ENABLE_SANITIZERS)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

file(GLOB_RECURSE MWV_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.c"
)

add_library(mwv_core STATIC ${MWV_CORE_SOURCES})
target_include_directories(mwv_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
)
if (UNIX AND NOT EMSCRIPTEN)
    target_link_libraries(mwv_core PUBLIC m)
endif()

if (MWV_BUILD_TESTS AND NOT EMSCRIPTEN)
    enable_testing()
    add_library(mwv_hal_test STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/test/mwv_hal_test.c"
    )
    target_include_directories(mwv_hal_test PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/hal"
        "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    )

    function(mwv_add_test name src)
        add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
        target_include_directories(${name} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/mwv_test"
            "${CMAKE_CURRENT_SOURCE_DIR}/hal"
        )
        target_link_libraries(${name} PRIVATE mwv_core mwv_hal_test)
        if (UNIX AND NOT APPLE)
            target_link_libraries(${name} PRIVATE m)
        endif()
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    mwv_add_test(test_moonwave_core tests/unit/test_moonwave_core.c)
endif()

if (MWV_BUILD_TOOLS AND NOT EMSCRIPTEN)
    add_executable(mwv_verify "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_suite/mwv_verify.c")
    target_link_libraries(mwv_verify PRIVATE mwv_core)
    if (UNIX AND NOT APPLE)
        target_link_libraries(mwv_verify PRIVATE m)
    endif()
    set_target_properties(mwv_verify PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools")
endif()

if (EMSCRIPTEN OR MWV_BUILD_WEB)
    add_executable(moonwave_web "${CMAKE_CURRENT_SOURCE_DIR}/platform/web/main_web.c")
    target_include_directories(moonwave_web PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/hal")
    target_link_libraries(moonwave_web PRIVATE mwv_core)
    set_target_properties(moonwave_web PROPERTIES OUTPUT_NAME "moonwave" SUFFIX ".js")
    target_link_options(moonwave_web PRIVATE
        "-sMODULARIZE=1"
        "-sEXPORT_NAME=MoonWaveModule"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_FUNCTIONS=['_malloc','_free','_mwv_web_init','_mwv_web_process','_mwv_web_service','_mwv_web_render','_mwv_web_fb_rgba','_mwv_web_button','_mwv_web_key','_mwv_web_encoder','_mwv_web_btn_led','_mwv_web_key_led']"
        "-sEXPORTED_RUNTIME_METHODS=['HEAPF32','HEAPU8']"
    )
endif()
