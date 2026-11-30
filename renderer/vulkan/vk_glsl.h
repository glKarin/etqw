#ifndef _VULKAN_VKGLSL_H
#define _VULKAN_VKGLSL_H

#include <stdint.h>

typedef enum shaderType_e
{
    SHADER_STAGE_VERTEX = 1,
    SHADER_STAGE_FRAGMENT,
    SHADER_STAGE_COMPUTE,
} shaderType_t;

#define VKSPIRV_NAME_LENGTH 32
typedef char VKSpirvName_t[VKSPIRV_NAME_LENGTH];

typedef enum VKSpirvType_e
{
    ST_UNIFORM = 0,
    ST_SAMPLER,
    ST_TOTAL,
} VKSpirvType_t;

typedef struct VKSpirvUniformBlock_s
{
    VKSpirvType_t type;
    int set;
    int binding;
    VKSpirvName_t name;
    int size; // TODO
    VKSpirvName_t *members;
    int numMembers;
} VKSpirvUniformBlock_t;

typedef struct VKSpirvUniformSampler_s
{
    VKSpirvType_t type;
    int set;
    int binding;
    VKSpirvName_t name;
} VKSpirvUniformSampler_t;

typedef union VKSpirvBinding_u
{
    VKSpirvType_t type;
    VKSpirvUniformBlock_t uniformBlock;
    VKSpirvUniformSampler_t sampler;
} VKSpirvBinding_t;

typedef struct VKSpirvSet_s
{
    int set;
    VKSpirvBinding_t *bindings;
    int count;
} VKSpirvSet_t;

typedef struct VKSpirvResource_s
{
    VKSpirvSet_t *sets;
    int count;
} VKSpirvResource_t;

// int VK_LoadFile(const char *path, uint8_t **data);
// int VK_SaveFile(const char *path, uint8_t *data, int length);

int VK_GLSL_LoadShaderFile(const char *path, uint8_t **data, int stage, const char *marcos);
int VK_GLSL_LoadShaderData(const char *path, const char *source, uint8_t **data, int stage, const char *marcos);

int VK_GLSL_CompileSPIRV( const char* filename, const char* dataGLSL, const int stage, uint32_t** spirvBuffer );
void VK_GLSL_FreeSource(void* spirvBuffer);

void VK_GLSL_GetSpirvResources(const uint32_t *data, int length, VKSpirvResource_t *ret);
void VK_GLSL_FreeSpirvResource(VKSpirvResource_t *set);

#endif //_VULKAN_VKGLSL_H