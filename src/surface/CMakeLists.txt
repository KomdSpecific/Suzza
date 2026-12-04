
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_UIRender_Moudle)


# ================== 纯UIVulkan接口无实现 ==================
add_library(Suzza_UIRender_Rhi INTERFACE)

target_include_directories(Suzza_UIRender_Rhi INTERFACE
	"${CMAKE_CURRENT_SOURCE_DIR}/rhi"
)
target_link_libraries(Suzza_UIRender_Rhi INTERFACE
	Vulkan::Vulkan
)


# ================== 设置引擎UI主体源码 ==================
file(GLOB_RECURSE UIRENDER_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/imgui/*.cpp"
)

add_library("${PROJECT_NAME}")
target_sources("${PROJECT_NAME}" PRIVATE ${UIRENDER_SOURCES})

target_include_directories("${PROJECT_NAME}" PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/imgui"
)

target_link_libraries("${PROJECT_NAME}" PUBLIC
	imgui_docking
	Vulkan::Vulkan

	Suzza_Shared_Moudle
	Suzza_Core_Moudle
	Suzza_UIRender_Rhi
)