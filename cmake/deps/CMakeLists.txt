cmake_minimum_required(VERSION 3.18)
project(simpleUI_deps NONE)

include(ExternalProject)

set(COMMON_ARGS
    -DCMAKE_INSTALL_PREFIX=${DEPS_PREFIX}
    -DCMAKE_PREFIX_PATH=${DEPS_PREFIX}
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5
    -DBUILD_TESTING=OFF
    -DCMAKE_INSTALL_LIBDIR=lib
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON
)

if(CMAKE_BUILD_TYPE)
    list(APPEND COMMON_ARGS -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE})
endif()

if(ANDROID_ABI)
    list(APPEND COMMON_ARGS
        -DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}
        -DANDROID_ABI=${ANDROID_ABI}
        -DANDROID_PLATFORM=${ANDROID_PLATFORM}
        -DANDROID_STL=${ANDROID_STL}
        -DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}
        -DCMAKE_FIND_ROOT_PATH=${DEPS_PREFIX}
    )
else()
    list(APPEND COMMON_ARGS
        -DCMAKE_C_COMPILER=${DEPS_C_COMPILER}
        -DCMAKE_CXX_COMPILER=${DEPS_CXX_COMPILER}
    )
    if(DEPS_COMPILER_ID STREQUAL "MSVC")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(DEPS_MSVC_RT MultiThreadedDebugDLL)
        else()
            set(DEPS_MSVC_RT MultiThreadedDLL)
        endif()
        list(APPEND COMMON_ARGS -DCMAKE_MSVC_RUNTIME_LIBRARY=${DEPS_MSVC_RT})
    endif()
endif()

if(NOT ANDROID_ABI)
    ExternalProject_Add(glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG ${GLFW_TAG}
        GIT_SHALLOW ON
        CMAKE_ARGS ${COMMON_ARGS}
            -DBUILD_SHARED_LIBS=OFF
            -DGLFW_BUILD_EXAMPLES=OFF
            -DGLFW_BUILD_TESTS=OFF
            -DGLFW_BUILD_DOCS=OFF
    )
endif()

ExternalProject_Add(sdl3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG ${SDL_TAG}
    GIT_SHALLOW ON
    CMAKE_ARGS ${COMMON_ARGS}
        -DSDL_SHARED=OFF
        -DSDL_STATIC=ON
        -DSDL_TESTS=OFF
        -DSDL_EXAMPLES=OFF
)

ExternalProject_Add(zlib
    GIT_REPOSITORY https://github.com/madler/zlib.git
    GIT_TAG ${ZLIB_TAG}
    GIT_SHALLOW ON
    CMAKE_ARGS ${COMMON_ARGS}
        -DZLIB_BUILD_SHARED=OFF
        -DZLIB_BUILD_STATIC=ON
        -DZLIB_BUILD_TESTING=OFF
        -DZLIB_BUILD_EXAMPLES=OFF
)

ExternalProject_Add(libpng
    GIT_REPOSITORY https://github.com/pnggroup/libpng.git
    GIT_TAG ${PNG_TAG}
    GIT_SHALLOW ON
    DEPENDS zlib
    CMAKE_ARGS ${COMMON_ARGS}
        -DBUILD_SHARED_LIBS=OFF
        -DPNG_SHARED=OFF
        -DPNG_TESTS=OFF
        -DPNG_TOOLS=OFF
        -DPNG_FRAMEWORK=OFF
        -DZLIB_ROOT=${DEPS_PREFIX}
        -DZLIB_USE_STATIC_LIBS=ON
)

ExternalProject_Add(freetype
    GIT_REPOSITORY https://github.com/freetype/freetype.git
    GIT_TAG ${FT_TAG}
    GIT_SHALLOW ON
    DEPENDS libpng zlib
    CMAKE_ARGS ${COMMON_ARGS}
        -DBUILD_SHARED_LIBS=OFF
        -DFT_REQUIRE_PNG=ON
        -DFT_REQUIRE_ZLIB=ON
        -DFT_DISABLE_BZIP2=ON
        -DFT_DISABLE_BROTLI=ON
        -DFT_DISABLE_HARFBUZZ=ON
        -DZLIB_ROOT=${DEPS_PREFIX}
        -DZLIB_USE_STATIC_LIBS=ON
        -DPNG_ROOT=${DEPS_PREFIX}
)

ExternalProject_Add(harfbuzz
    GIT_REPOSITORY https://github.com/harfbuzz/harfbuzz.git
    GIT_TAG ${HB_TAG}
    GIT_SHALLOW ON
    DEPENDS freetype
    CMAKE_ARGS ${COMMON_ARGS}
        -DBUILD_SHARED_LIBS=OFF
        -DHB_HAVE_FREETYPE=ON
        -DHB_BUILD_SUBSET=ON
        -DHB_BUILD_UTILS=OFF
        -DHB_HAVE_GLIB=OFF
        -DHB_HAVE_ICU=OFF
        -DHB_HAVE_GRAPHITE2=OFF
)

ExternalProject_Add(utf8proc
    GIT_REPOSITORY https://github.com/JuliaStrings/utf8proc.git
    GIT_TAG ${UTF8PROC_TAG}
    GIT_SHALLOW ON
    CMAKE_ARGS ${COMMON_ARGS}
        -DBUILD_SHARED_LIBS=OFF
        -DUTF8PROC_ENABLE_TESTING=OFF
)