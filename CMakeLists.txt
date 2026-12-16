#   General simpleUI projects build configuration
#
#   CMake envieronment creation flags:
#   -DGLES30=ON/OFF - swap between new 4.6 OpenGL and GL ES 3.0 for mobiles or Mac OS
#   -DEXCLUDE_SIMPLEUI_EXTENSION=ON/OFF - exclude extension with additional classes [check SUIextension.* files]
#   -DSIMPLEUI_TEST=ON/OFF - test mode for simpleui (runs tests on SUI work start)
#
#   Change this file only if you know how your changes will affect on build stage
#

cmake_minimum_required(VERSION 3.18)
project(simpleui_build LANGUAGES C CXX)

get_property(SUI_MULTI GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)

if(NOT SUI_MULTI AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

if(SUI_MULTI)
    set(SUI_CONFIGS Debug Release)
else()
    set(SUI_CONFIGS ${CMAKE_BUILD_TYPE})
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compilation flags here ⬇️ (basically -O2 -DNDEBUG for full optimization)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
else()
    set(CMAKE_CXX_FLAGS_RELEASE "-g -O0") #-O2 -DNDEBUG
endif()

option(EXCLUDE_SIMPLEUI_EXTENSION "Include simpleUI extension to project" OFF)
option(SIMPLEUI_TEST "Test flag for simpleUI (additional asserts and tests)" OFF)

# Dependencies version tags here ⬇️ (I’m testing on these versions so compatibility issues may arise on others)
set(HB_TAG "11.2.1" CACHE STRING "")
set(SDL_TAG "release-3.2.22" CACHE STRING "")
set(FT_TAG "VER-2-13-3" CACHE STRING "")
set(UTF8PROC_TAG "v2.10.0" CACHE STRING "")
set(ZLIB_TAG "v1.3.1" CACHE STRING "")
set(PNG_TAG "v1.6.50" CACHE STRING "")

if(ANDROID)
    set(TOOLCHAIN "Android/${ANDROID_ABI}")
    set(GLES30 ON CACHE BOOL "" FORCE)
else()
    set(TOOLCHAIN "${CMAKE_CXX_COMPILER_ID}")
endif()
set(LIB_ROOT "${CMAKE_SOURCE_DIR}/lib/${TOOLCHAIN}")
#set(BIN_ROOT "${CMAKE_SOURCE_DIR}/bin/${TOOLCHAIN}")

foreach(cfg IN LISTS SUI_CONFIGS)
    set(LIB_DIR "${LIB_ROOT}/${cfg}")
    #set(BIN_DIR "${BIN_ROOT}/${cfg}")
    set(STAGE_DIR "${CMAKE_BINARY_DIR}/deps_stage/${cfg}")
    set(BUILD_DIR "${CMAKE_BINARY_DIR}/deps_build/${cfg}")

    #file(MAKE_DIRECTORY "${BIN_DIR}")

    if(NOT EXISTS "${LIB_DIR}/.deps_ok")
        file(MAKE_DIRECTORY "${BUILD_DIR}" "${STAGE_DIR}")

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
        if(CMAKE_GENERATOR_PLATFORM)
            list(APPEND DEPS_EXTRA_ARGS -A ${CMAKE_GENERATOR_PLATFORM})
        endif()

        execute_process(
            COMMAND ${CMAKE_COMMAND}
                -G "${CMAKE_GENERATOR}"
                -S "${CMAKE_SOURCE_DIR}/cmake/deps"
                -B "${BUILD_DIR}"
                -DCMAKE_BUILD_TYPE=${cfg}
                -DDEPS_PREFIX=${STAGE_DIR}
                -DDEPS_C_COMPILER=${CMAKE_C_COMPILER}
                -DDEPS_CXX_COMPILER=${CMAKE_CXX_COMPILER}
                -DDEPS_COMPILER_ID=${CMAKE_CXX_COMPILER_ID}
                -DFT_TAG=${FT_TAG}
                -DHB_TAG=${HB_TAG}
                -DSDL_TAG=${SDL_TAG}
                -DUTF8PROC_TAG=${UTF8PROC_TAG}
                -DZLIB_TAG=${ZLIB_TAG}
                -DPNG_TAG=${PNG_TAG}
                ${DEPS_EXTRA_ARGS}
            RESULT_VARIABLE DEPS_RES
        )
        if(NOT DEPS_RES EQUAL 0)
            message(FATAL_ERROR "deps configure failed (${cfg})")
        endif()

        execute_process(
            COMMAND ${CMAKE_COMMAND} --build "${BUILD_DIR}" --config ${cfg}
            RESULT_VARIABLE DEPS_RES
        )
        if(NOT DEPS_RES EQUAL 0)
            message(FATAL_ERROR "deps build failed (${cfg})")
        endif()

        file(MAKE_DIRECTORY "${LIB_DIR}")
        file(COPY "${STAGE_DIR}/lib/" DESTINATION "${LIB_DIR}"
             PATTERN "cmake" EXCLUDE PATTERN "pkgconfig" EXCLUDE)
#        if(EXISTS "${STAGE_DIR}/bin")
#            file(GLOB STAGED_DLLS "${STAGE_DIR}/bin/*.dll")
#            if(STAGED_DLLS)
#                file(COPY ${STAGED_DLLS} DESTINATION "${BIN_DIR}")
#            endif()
#        endif()
        file(COPY "${STAGE_DIR}/include/" DESTINATION "${CMAKE_SOURCE_DIR}/include")
        file(WRITE "${LIB_DIR}/.deps_ok" "")
    endif()
endforeach()

function(sui_find var mode)
    set(ok TRUE)
    foreach(cfg IN LISTS SUI_CONFIGS)
        find_library(${var}_${cfg} NAMES ${ARGN} PATHS "${LIB_ROOT}/${cfg}" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
        if(NOT ${var}_${cfg})
            set(ok FALSE)
            if(mode STREQUAL "REQUIRED")
                message(FATAL_ERROR "${ARGN} not found in ${LIB_ROOT}/${cfg}, delete it and reconfigure")
            endif()
        endif()
    endforeach()
    if(NOT ok)
        set(${var} "" PARENT_SCOPE)
    elseif(SUI_MULTI)
        set(${var} "$<IF:$<CONFIG:Debug>,${${var}_Debug},${${var}_Release}>" PARENT_SCOPE)
    else()
        set(${var} "${${var}_${CMAKE_BUILD_TYPE}}" PARENT_SCOPE)
    endif()
endfunction()

if(ANDROID)
    add_library(main SHARED
        examples/01_basics_and_animations.cpp
        src/simpleUI.cpp
        src/SUIcore.cpp
        src/SUIshader.cpp
    )

    if(NOT EXCLUDE_SIMPLEUI_EXTENSION)
        target_sources(main PRIVATE src/SUIextension.cpp)
    endif()
    set(SUI_TARGET main)
else()
    add_executable(simpleui_build
        examples/01_basics_and_animations.cpp
        src/simpleUI.cpp
        src/SUIcore.cpp
        src/SUIshader.cpp
    )

    if(NOT EXCLUDE_SIMPLEUI_EXTENSION)
        target_sources(simpleui_build PRIVATE src/SUIextension.cpp)
    endif()

    set(SUI_TARGET simpleui_build)
endif()

if(EXCLUDE_SIMPLEUI_EXTENSION)
    target_compile_definitions(${SUI_TARGET} PRIVATE EXCLUDE_SIMPLEUI_EXTENSION)
endif()

if (SIMPLEUI_TEST)
    target_compile_definitions(${SUI_TARGET} PRIVATE SIMPLEUI_TEST)
endif()

sui_find(SUI_SDL3 REQUIRED SDL3-static SDL3-staticd SDL3 SDL3d)
sui_find(SUI_FREETYPE REQUIRED freetype libfreetype freetyped)
sui_find(SUI_HB REQUIRED harfbuzz)
sui_find(SUI_UTF8PROC REQUIRED utf8proc utf8proc_static libutf8proc)
sui_find(SUI_PNG REQUIRED libpng16_static libpng16_staticd png16 png libpng16 libpng libpng16_static)
sui_find(SUI_ZLIB REQUIRED zlibstatic zlibstaticd z zs zlib libzs zsd)

set(SUI_HB_EXTRA "")
foreach(n harfbuzz-gpu harfbuzz-raster harfbuzz-vector)
    sui_find(SUI_${n} OPTIONAL ${n})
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
    ${SUI_SDL3}
    ${SUI_HB}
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
    set_target_properties(${SUI_TARGET} PROPERTIES INSTALL_RPATH "$ORIGIN")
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

# Assets copying to build folder ⬇️

if(NOT ANDROID)
    add_custom_command(TARGET ${SUI_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/Fonts" "$<TARGET_FILE_DIR:${SUI_TARGET}>/Fonts"

#       COMMAND ${CMAKE_COMMAND} -E copy_directory
#           "${CMAKE_SOURCE_DIR}/YOUR_FOLDER" "$<TARGET_FILE_DIR:${SUI_TARGET}>/YOUR_FOLDER"

    )
endif()