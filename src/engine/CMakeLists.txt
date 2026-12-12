
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_Engine_Moudle)


# ==================设置引擎主体源码==================
file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_library("${PROJECT_NAME}")
target_sources("${PROJECT_NAME}" PRIVATE ${ENGINE_SOURCES})

target_include_directories("${PROJECT_NAME}" PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries("${PROJECT_NAME}"
	PUBLIC
		glfw
		glm

		Suzza_Shared_Moudle
		Suzza_Core_Moudle

		Suzza_Render_Scene
		Brocast_Delegate_Moudle

	PRIVATE
		Suzza_Application
		Suzza_Platform_Moudle						# 窗口平台模块
		Suzza_Scene_Moudle							# 场景物体模块
		Suzza_Surface_Backend						# imgui实现模块
		Suzza_Render_Backend						# 渲染后端模块

		Image_Loader_Moudle
		Model_Loader_Moudle
)

# 主Cmake开启编辑器
if(SUZZA_ENABLE_EDITOR)
	target_link_libraries("${PROJECT_NAME}" PRIVATE
		Suzza_Editor_Moudle							# 编辑器模块
	)
endif()