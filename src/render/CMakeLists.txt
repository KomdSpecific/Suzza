
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_Render_Moudle)


# ============ RHI 中立层(不含任何图形 API 头文件) ============
add_library(Suzza_Render_Rhi INTERFACE)

target_include_directories(Suzza_Render_Rhi INTERFACE
	"${CMAKE_CURRENT_SOURCE_DIR}/rhi"
)

target_link_libraries(Suzza_Render_Rhi INTERFACE
	Suzza_Shared_Moudle
	Suzza_Core_Moudle

	Brocast_Delegate_Moudle
)


# =============== 引擎渲染层 ================
add_library(Suzza_Render_Scene)
file(GLOB_RECURSE RENDER_SCENE_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/scene/*.cpp"
)
target_sources(Suzza_Render_Scene PRIVATE ${RENDER_SCENE_SOURCES})

target_include_directories(Suzza_Render_Scene PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/scene"
)

target_link_libraries(Suzza_Render_Scene PUBLIC
	Suzza_Render_Rhi
	Suzza_Render_Vulkan
	Brocast_Delegate_Moudle
	Image_Loader_Moudle
	Model_Loader_Moudle
)


# ============ Vulkan 核心对象层 ============
add_library(Suzza_Vulkan_Core)
file(GLOB_RECURSE VULKAN_CORE_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/vulkan/core/*.cpp"
)
target_sources(Suzza_Vulkan_Core PRIVATE ${VULKAN_CORE_SOURCES})

target_include_directories(Suzza_Vulkan_Core PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/vulkan/core"
)

target_link_libraries(Suzza_Vulkan_Core PUBLIC
	Vulkan::Vulkan

	glfw
	glm
	Suzza_Render_Rhi
)


# ============ Vulkan 设备/后端层 ============
# Vulkan render后端
add_library(Suzza_Render_Vulkan)
file(GLOB_RECURSE VULKAN_RENDER_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/vulkan/device/*.cpp"
)
target_sources(Suzza_Render_Vulkan PRIVATE ${VULKAN_RENDER_SOURCES})

target_include_directories(Suzza_Render_Vulkan PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/vulkan/device"
	"${CMAKE_CURRENT_SOURCE_DIR}/vulkan/core"
)

if(PRODUCTION_BUILD)
	target_link_libraries(Suzza_Render_Vulkan PUBLIC
		Vulkan::Vulkan
	
		Suzza_Render_Rhi
		Suzza_Vulkan_Core
		Suzza_UISurface_Rhi
	)
else()
	target_link_libraries(Suzza_Render_Vulkan PUBLIC
		Vulkan::Vulkan
	
		Suzza_Render_Rhi
		Suzza_Vulkan_Core
		Suzza_UISurface_Stub
	)
endif()