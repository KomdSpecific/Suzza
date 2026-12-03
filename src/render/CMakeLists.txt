
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_Render_Moudle)


add_library(Suzza_Render_Rhi INTERFACE)

target_include_directories(Suzza_Render_Rhi INTERFACE
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${CMAKE_CURRENT_SOURCE_DIR}/backend"
)

target_link_libraries(Suzza_Render_Rhi INTERFACE
	Suzza_Shared_Moudle
	Suzza_Core_Moudle
)


# ==================设置Vulkan后端源码==================
file(GLOB_RECURSE VULKAN_RENDER_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/backend/vulkan/*.cpp"
)

# Vulkan render后端
add_library(Suzza_Render_Vulkan)
target_sources(Suzza_Render_Vulkan PRIVATE ${VULKAN_RENDER_SOURCES})

target_include_directories(Suzza_Render_Vulkan PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${CMAKE_CURRENT_SOURCE_DIR}/backend"
)

target_link_libraries(Suzza_Render_Vulkan PUBLIC
	Vulkan::Vulkan

	Suzza_Render_Rhi
	Suzza_Shared_Moudle
	Suzza_Core_Moudle
	Suzza_Engine_Moudle
)