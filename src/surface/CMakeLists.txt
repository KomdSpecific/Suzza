
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_UISurface_Moudle)


# ================== 纯UIVulkan接口无实现 ==================
if(SUZZA_ENABLE_EDITOR OR SUZZA_BACKEND_VULKAN)
	add_library(Suzza_UISurface_Rhi INTERFACE)
	
	target_include_directories(Suzza_UISurface_Rhi INTERFACE
		"${CMAKE_CURRENT_SOURCE_DIR}/rhi"
	)
	target_link_libraries(Suzza_UISurface_Rhi INTERFACE
		Vulkan::Vulkan
		Suzza_Shared_Moudle
	)
endif()


if(SUZZA_ENABLE_EDITOR)
# ================== 设置引擎UI主体源码 ==================
	file(GLOB_RECURSE UISURFACE_SOURCES CONFIGURE_DEPENDS
		"${CMAKE_CURRENT_SOURCE_DIR}/imgui/*.cpp"
	)
	
	add_library("${PROJECT_NAME}")
	target_sources("${PROJECT_NAME}" PRIVATE ${UISURFACE_SOURCES})
	
	target_include_directories("${PROJECT_NAME}" PUBLIC
		"${CMAKE_CURRENT_SOURCE_DIR}/imgui"
	)
	
	target_link_libraries("${PROJECT_NAME}" PUBLIC
		imgui_docking
		Vulkan::Vulkan
	
		Suzza_Core_Moudle
		Suzza_UISurface_Rhi
	)
	
	# 给主Cmake的 Suzza_Render_Backend 注册为当前后端
	target_link_libraries(Suzza_Render_Backend INTERFACE "${PROJECT_NAME}")
endif()
	
if(SUZZA_BACKEND_VULKAN)
# ================== 设置引擎UI空实现 ==================
	add_library(Suzza_UISurface_Stub)
	target_sources(Suzza_UISurface_Stub PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/stub/UIVulkanImplStub.cpp")
	target_link_libraries(Suzza_UISurface_Stub PUBLIC
		Suzza_UISurface_Rhi
	)
endif()