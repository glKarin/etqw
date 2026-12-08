cmake_minimum_required(VERSION 3.25)

project(vk_glsl)

SET(GLSLANG_TARGET_PREFIX "idtech4_")

SET(VULKAN_LIBS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../externlibs/vulkan)

add_subdirectory(${VULKAN_LIBS_PATH} externlibs/vulkan)

# Request C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(idtech4_vkglsl STATIC vk_glsl.cpp)

if(SPIRV_OPTIMIZER)
    message(STATUS "Build SPIRV optimizer support")
    set_target_properties(idtech4_vkglsl PROPERTIES COMPILE_DEFINITIONS "_SPIRV_OPTIMIZER")
endif()

target_link_libraries(idtech4_vkglsl "${GLSLANG_TARGET_PREFIX}glslang" "${GLSLANG_TARGET_PREFIX}SPIRV" "${GLSLANG_TARGET_PREFIX}spirv-cross-core")

target_include_directories(idtech4_vkglsl PRIVATE ${VULKAN_LIBS_PATH})



set(VULKAN_DEP_LIBS "idtech4_vkglsl" "idtech4_vma" PARENT_SCOPE)
