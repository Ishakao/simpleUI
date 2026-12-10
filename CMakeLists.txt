cmake_minimum_required(VERSION 3.18)
project(simpleUI_test LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDebugDLL")
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
    endif()
else()
    set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")
endif()

option(EXCLUDE_SIMPLEUI_EXTENSION "Include simpleUI extension to project" ON)

set(HB_TAG "11.2.1" CACHE STRING "")
set(SDL_TAG "release-3.2.22" CACHE STRING "")
set(GLFW_TAG "3.4" CACHE STRING "")
set(FT_TAG "VER-2-13-3" CACHE STRING "")
set(UTF8PROC_TAG "v2.10.0" CACHE STRING "")

if(ANDROID)
    set(TOOLCHAIN "Android/${ANDROID_ABI}")
    set(GLES30 ON CACHE BOOL "" FORCE)
else()
    set(TOOLCHAIN "${CMAKE_CXX_COMPILER_ID}")
endif()
set(LIB_DIR "${CMAKE_SOURCE_DIR}/lib/${TOOLCHAIN}")
set(BIN_DIR "${CMAKE_SOURCE_DIR}/bin/${TOOLCHAIN}")
set(STAGE_DIR "${CMAKE_BINARY_DIR}/deps_stage")

if(NOT EXISTS "${LIB_DIR}/.deps_ok")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/deps_build" "${STAGE_DIR}")

    set(DEPS_EXTRA_ARGS "")
    if(ANDROID)
        list(APPEND DEPS_EXTRA_ARGS
            -DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}
            -DANDROID_ABI=${ANDROID_ABI}
            -DANDROID_PLATFORM=${ANDROID_PLATFORM}
            -DANDROID_STL=${ANDROID_STL}
            -DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}
        )
    endif()

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_BUILD_TYPE_STR "-DCMAKE_BUILD_TYPE=Debug")
    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        set(CMAKE_BUILD_TYPE_STR "-DCMAKE_BUILD_TYPE=Release")
    endif()

    execute_process(
        COMMAND ${CMAKE_COMMAND}
            -G "${CMAKE_GENERATOR}"
            -S "${CMAKE_SOURCE_DIR}/cmake/deps"
            -B "${CMAKE_BINARY_DIR}/deps_build"
            ${CMAKE_BUILD_TYPE_STR}
            -DDEPS_PREFIX=${STAGE_DIR}
            -DDEPS_C_COMPILER=${CMAKE_C_COMPILER}
            -DDEPS_CXX_COMPILER=${CMAKE_CXX_COMPILER}
            -DDEPS_COMPILER_ID=${CMAKE_CXX_COMPILER_ID}
            -DGLFW_TAG=${GLFW_TAG}
            -DFT_TAG=${FT_TAG}
            -DHB_TAG=${HB_TAG}
            -DSDL_TAG=${SDL_TAG}
            -DUTF8PROC_TAG=${UTF8PROC_TAG}
            ${DEPS_EXTRA_ARGS}
        RESULT_VARIABLE DEPS_RES
    )
    if(NOT DEPS_RES EQUAL 0)
        message(FATAL_ERROR "deps configure failed")
    endif()

    execute_process(
        COMMAND ${CMAKE_COMMAND} --build "${CMAKE_BINARY_DIR}/deps_build" --config ${CMAKE_BUILD_TYPE}
        RESULT_VARIABLE DEPS_RES
    )
    if(NOT DEPS_RES EQUAL 0)
        message(FATAL_ERROR "deps build failed")
    endif()

    file(MAKE_DIRECTORY "${LIB_DIR}" "${BIN_DIR}")
    file(COPY "${STAGE_DIR}/lib/" DESTINATION "${LIB_DIR}"
         PATTERN "cmake" EXCLUDE PATTERN "pkgconfig" EXCLUDE)
    if(EXISTS "${STAGE_DIR}/bin")
        file(GLOB STAGED_DLLS "${STAGE_DIR}/bin/*.dll")
        if(STAGED_DLLS)
            file(COPY ${STAGED_DLLS} DESTINATION "${BIN_DIR}")
        endif()
    endif()
    file(COPY "${STAGE_DIR}/include/" DESTINATION "${CMAKE_SOURCE_DIR}/include")
    file(WRITE "${LIB_DIR}/.deps_ok" "")
endif()

function(sui_find var)
    find_library(${var} NAMES ${ARGN} PATHS "${LIB_DIR}" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
    if(NOT ${var})
        message(FATAL_ERROR "${ARGN} not found in ${LIB_DIR}, delete it and reconfigure")
    endif()
endfunction()

if(NOT ANDROID)
    sui_find(SUI_GLFW glfw3dll glfw3 glfw)
endif()

if(ANDROID)
    add_library(main SHARED
        examples/01_basics_and_animations.cpp
        src/simpleUI.cpp
        src/SUIcore.cpp
    )

    if (NOT EXCLUDE_SIMPLEUI_EXTENSION)
        add_library(SIMPLEUI_TEST PRIVATE
            src/SUIextension.cpp
        )
    endif()
    set(SUI_TARGET main)
else()
    add_executable(SIMPLEUI_TEST
        #WIN32
        examples/01_basics_and_animations.cpp
        src/simpleUI.cpp
        src/SUIcore.cpp
    )

    if (NOT EXCLUDE_SIMPLEUI_EXTENSION)
        target_sources(SIMPLEUI_TEST PRIVATE
            src/SUIextension.cpp
        )
    endif()

    set(SUI_TARGET SIMPLEUI_TEST)
endif()

if (EXCLUDE_SIMPLEUI_EXTENSION)
        target_compile_definitions(${SUI_TARGET} PRIVATE EXCLUDE_SIMPLEUI_EXTENSION)
endif()

sui_find(SUI_SDL3 SDL3-static SDL3)
sui_find(SUI_FREETYPE freetype libfreetype freetyped)
sui_find(SUI_HB harfbuzz)
sui_find(SUI_HB_SUBSET harfbuzz-subset)
sui_find(SUI_UTF8PROC utf8proc utf8proc_static libutf8proc)

sui_find(SUI_PNG png16 png libpng16 libpng libpng16_static libpng16_staticd)
sui_find(SUI_ZLIB z zs zlib zlibstatic libzs zsd)

set(SUI_HB_EXTRA "")
foreach(n harfbuzz-gpu harfbuzz-raster harfbuzz-vector)
    find_library(SUI_${n} NAMES ${n} PATHS "${LIB_DIR}" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
    if(SUI_${n})
        list(APPEND SUI_HB_EXTRA ${SUI_${n}})
    endif()
endforeach()

target_include_directories(${SUI_TARGET} PRIVATE
    include
    include/freetype2
    include/harfbuzz
    third_party/glad/include
)

option(GLES30 "Use OpenGL ES 3.0" OFF)

if(GLES30)
    add_library(glad STATIC third_party/glad/src/gles2.c)
    target_compile_definitions(glad PUBLIC GLES30)
else()
    add_library(glad STATIC third_party/glad/src/gl.c)
endif()

target_include_directories(glad PUBLIC third_party/glad/include)
target_link_libraries(${SUI_TARGET} PRIVATE glad)

target_link_libraries(${SUI_TARGET} PRIVATE
    ${SUI_GLFW}
    ${SUI_SDL3}
    ${SUI_HB}
    ${SUI_HB_SUBSET}
    ${SUI_HB_EXTRA}
    ${SUI_FREETYPE}
    ${SUI_PNG}
    ${SUI_ZLIB}
    ${SUI_UTF8PROC}
)

if(ANDROID)
    target_link_libraries(${SUI_TARGET} PRIVATE GLESv3 EGL android log OpenSLES)
elseif(UNIX AND NOT APPLE)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
    target_include_directories(${SUI_TARGET} PRIVATE ${GTK3_INCLUDE_DIRS})
    target_link_directories(${SUI_TARGET} PRIVATE ${GTK3_LIBRARY_DIRS})
    target_link_libraries(${SUI_TARGET} PRIVATE ${GTK3_LIBRARIES} X11 GL m pthread dl)
    target_compile_options(${SUI_TARGET} PRIVATE ${GTK3_CFLAGS_OTHER})
    set_target_properties(${SUI_TARGET} PROPERTIES
        BUILD_RPATH "${LIB_DIR}"
        INSTALL_RPATH "$ORIGIN"
    )
endif()

if(WIN32)
    target_link_libraries(${SUI_TARGET} PRIVATE
        winmm gdi32 setupapi imm32 version ole32 oleaut32 cfgmgr32 advapi32 shell32 user32
    )
endif()

target_compile_definitions(${SUI_TARGET} PRIVATE API_LIB_EXPORT= UTF8PROC_STATIC)

if(MSVC)
    target_compile_options(${SUI_TARGET} PRIVATE /W0)
else()
    target_compile_options(${SUI_TARGET} PRIVATE -w)
    if(WIN32)
        target_link_options(${SUI_TARGET} PRIVATE -static)
    endif()
endif()

if(NOT ANDROID)
    file(GLOB RUNTIME_DLLS "${BIN_DIR}/*.dll")
    if(RUNTIME_DLLS)
        add_custom_command(TARGET ${SUI_TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${RUNTIME_DLLS} $<TARGET_FILE_DIR:${SUI_TARGET}>
        )
    endif()

    add_custom_command(TARGET ${SUI_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/Fonts $<TARGET_FILE_DIR:${SUI_TARGET}>/Fonts
    )
endif()