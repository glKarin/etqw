cmake_minimum_required(VERSION 3.25)

# build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release")
endif()

set(BUILD_SHARED_LIBS FALSE)

if(SPIRV_OPTIMIZER)
add_subdirectory(SPIRV-Headers)
add_subdirectory(SPIRV-Tools)
else()
set(GLSLANG_FORCE_DISABLE_OPT TRUE)
endif()

add_subdirectory(glslang)
add_subdirectory(SPIRV-Cross)
add_subdirectory(vma)
