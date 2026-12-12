
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_Editor_Moudle)


# 主Cmake未开启编辑器
if(NOT SUZZA_ENABLE_EDITOR)
	return()
endif()

# ==================设置引擎主体源码==================
file(GLOB_RECURSE EDITOR_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_library("${PROJECT_NAME}")
target_sources("${PROJECT_NAME}" PRIVATE ${EDITOR_SOURCES})

target_include_directories("${PROJECT_NAME}" PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries("${PROJECT_NAME}"
	PUBLIC
		glfw
		glm
		Vulkan::Vulkan

		Suzza_Shared_Moudle
		Suzza_Core_Moudle

		Suzza_Render_Scene
		
	PRIVATE
		Suzza_Application
		Suzza_Platform_Moudle						# 窗口平台模块
		Suzza_Reflect_Moudle						# 反射模块
		Suzza_UISurface_Rhi
		Suzza_UISurface_Moudle						# imgui 实现, 只在 editor 侧
		Suzza_Render_Rhi							# 渲染抽象模块
		Suzza_Render_Vulkan
		Suzza_Scene_Moudle							# 场景物体模块
)