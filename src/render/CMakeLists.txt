
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_Render_Moudle)


# ============ RHI 中立层(不含任何图形 API 头文件) ============
add_library(Suzza_Render_Rhi INTERFACE)

target_include_directories(Suzza_Render_Rhi INTERFACE
	"${CMAKE_CURRENT_SOURCE_DIR}/rhi"
)

target_link_libraries(Suzza_Render_Rhi INTERFACE
	glm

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
	Brocast_Delegate_Moudle
	Image_Loader_Moudle
	Model_Loader_Moudle
)
# ============ 选择后端关键逻辑: 按后端分发 ============
if(SUZZA_BACKEND_VULKAN)
	add_subdirectory(vulkan)
elseif(SUZZA_BACKEND_D3D12)
	add_subdirectory(d3d12)
endif()