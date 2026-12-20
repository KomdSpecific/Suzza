# ============ D3D12 核心对象层 ============
add_library(Suzza_D3D12_Core)
file(GLOB_RECURSE D3D12_CORE_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/core/*.cpp"
)
target_sources(Suzza_D3D12_Core PRIVATE ${D3D12_CORE_SOURCES})

target_include_directories(Suzza_D3D12_Core PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/core"
)

target_link_libraries(Suzza_D3D12_Core PUBLIC
	glfw
	glm

	Suzza_Render_Rhi
	dxguid
	d3d12
	dxgi
	d3dcompiler
)


# ============ D3D12 设备/后端层 ============
# D3D12 render后端
add_library(Suzza_Render_D3D12)
file(GLOB_RECURSE D3D12_RENDER_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/device/*.cpp"
)
target_sources(Suzza_Render_D3D12 PRIVATE ${D3D12_RENDER_SOURCES})

target_include_directories(Suzza_Render_D3D12 PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/device"
)

target_link_libraries(Suzza_Render_D3D12 PUBLIC
	Suzza_Render_Rhi
	Suzza_D3D12_Core
)

# 给主Cmake的 Suzza_Render_Backend 注册为当前后端
target_link_libraries(Suzza_Render_Backend INTERFACE Suzza_Render_D3D12)