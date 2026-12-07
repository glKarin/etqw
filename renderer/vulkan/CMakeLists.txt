cmake_minimum_required(VERSION 3.25)

project(vk_glsl)

SET(GLSLANG_TARGET_PREFIX "idtech4_")

SET(GLSLANG_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../externlibs/glslang)

add_subdirectory(${GLSLANG_PATH} externlibs/glslang)

set(CMAKE_CXX_STANDARD "11")

add_library(idtech4_vkglsl STATIC vk_glsl.cpp)

target_link_libraries(idtech4_vkglsl "${GLSLANG_TARGET_PREFIX}glslang" "${GLSLANG_TARGET_PREFIX}SPIRV" "${GLSLANG_TARGET_PREFIX}spirv-cross-core")

target_include_directories(idtech4_vkglsl PRIVATE ${GLSLANG_PATH})

SET(VMA_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../../externlibs/vma)

add_subdirectory(${VMA_PATH} externlibs/vma)

set(VULKAN_DEP_LIBS "idtech4_vkglsl" "idtech4_vma" PARENT_SCOPE)
