
cmake_minimum_required (VERSION 3.8)

set(CMAKE_CXX_STANDARD 20)

project (Suzza_Platform_Moudle)


# ================== 设置窗口平台主体源码 ==================
file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

add_library("${PROJECT_NAME}")
target_sources("${PROJECT_NAME}" PRIVATE ${PLATFORM_SOURCES})

target_include_directories("${PROJECT_NAME}" PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries("${PROJECT_NAME}" PUBLIC
	glfw
	glm
	Vulkan::Vulkan
	Suzza_Shared_Moudle
	Suzza_Core_Moudle
	Brocast_Delegate_Moudle
)