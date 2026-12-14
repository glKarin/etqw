## DOOM 3/QUAKE 4/Prey(2006) Vulkan/OpenGL/ES 
## Enemy Territory: Quake Wars on DOOM3 GPL OpenGL/ES 

-------------------

> Not supported
* [ ] ETC/ETC2 compression image
* [ ] Copy depth/stencil image to image if MSAA enabled
* ...  
  
  
> Bugs
* [ ] Copy framebuffer image for postprocess when vision triggered
* [ ] Capture to file/screenshot
* ...  
  
  
> Changes with OpenGL/ES
* [x] DXT compression images on Android

-------------------

#### Build

> Source code
* [renderer/vulkan](renderer/vulkan/ ':include')

> CMake
* VULKAN=ON
```
cmake -DBUILD_ETQW=OFF -DBUILD_D3=ON -DBUILD_Q4=ON -DBUILD_PREY=ON -DTOOLS=OFF -DDEDICATED=OFF -DVULKAN=ON CMakeLists.txt
```

> Macros
* _VULKAN

-------------------

#### New cvars

| CVar | Type | Default | Description | Flag | Range | Scope | Remark | Platform |
|:---|:---:|:--:|:---|:---:|:---:|:---|:---|:---:|
| harm_r_renderBackend | String | opengl | renderer backend | INIT | opengl, vulkan | Engine/Renderer |  | All |
| r_vkUsePipelineCache | Bool | 0 | using pipeline cache | ARCHIVE |  | Engine/Renderer |  | All |
| r_vkEnableValidationLayer | Bool | 0 | enable validation layer | INIT |  | Engine/Renderer |  | All |
| r_vkSetDebugInfo | Integer | 0 | setup object debug info | INIT | 0, 1, 2 | Engine/Renderer |  | All |
| r_vkUseGlobalUniform | Bool | 0 | using global uniform | ARCHIVE |  | Engine/Renderer |  | All |
| r_vkShrinkStagingBuffer | Bool | 0 | shrink staging buffer | ARCHIVE |  | Engine/Renderer |  | All |
| r_vkPhysicalDevice | Integer | -1 | force select physical device | ARCHIVE |  | Engine/Renderer |  | All |
| r_vkUseDynamicRendering | Bool | 0 | using dynamic rendering | ARCHIVE |  | Engine/Renderer |  | All |
| r_vkOptimizeSPIRV | Bool | 0 | enable SPIRV optimizer | ARCHIVE |  | Engine/Renderer |  | All |

-------------------

#### New commands

| Command | Description | Usage | Scope | Remark | Platform |
|:---|:---|:---|:---|:---|:---:|

-------------------

> Run
1. Execute `DOOM3 +set r_multithread 1 +set r_useShadowMapping 1 +set harm_r_stencilShadowTranslucent 1 +set harm_r_stencilShadowSoft 1 +set r_forceShadowMapsOnAlphaTestedSurfaces 1 +set s_useOpenAL 1 +set harm_r_renderBackend vulkan`.
