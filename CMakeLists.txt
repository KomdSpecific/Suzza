# CMakeList.txt: SuzzaEngine 的 CMake 项目
# 项目特定的逻辑。
#
cmake_minimum_required (VERSION 3.20)

set(CMAKE_CXX_STANDARD 20)

project (SuzzaEngine)

# 在正式发布时将此设置为ON而不是OFF
# 设置是否为生产构建
# Make Sure PRODUCTION_BUILD WHEN SEND TO INTERNET
set(PRODUCTION_BUILD OFF CACHE BOOL "Make this a production build")
# 开启compile_commands.json生成
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "Generate compile_commands.json")
# 通过修改 SUZZA_RENDER_BACKEND 以切换渲染后端
set(SUZZA_RENDER_BACKEND "VULKAN" CACHE STRING "渲染后端: VULKAN | D3D12")


# ---------------------- 渲染后端选择 ----------------------
set_property(CACHE SUZZA_RENDER_BACKEND PROPERTY STRINGS "VULKAN" "D3D12")
string(TOUPPER "${SUZZA_RENDER_BACKEND}" SUZZA_RENDER_BACKEND)

set(SUZZA_BACKEND_VULKAN OFF)
set(SUZZA_BACKEND_D3D12 OFF)
if(SUZZA_RENDER_BACKEND STREQUAL "VULKAN")
	set(SUZZA_BACKEND_VULKAN ON)
elseif(SUZZA_RENDER_BACKEND STREQUAL "D3D12")
	set(SUZZA_BACKEND_D3D12 ON)
else()
	message(FATAL_ERROR "SUZZA_RENDER_BACKEND 只能是 VULKAN 或 D3D12, 当前: '${SUZZA_RENDER_BACKEND}'")
endif()

# 编辑器当前强依赖 Vulkan, 当前定义为 "Vulkan 专属可选组件"
# 当前如果开启编辑器, 那么必然使用Vulkan做后端
set(_SUZZA_EDITOR_DEFAULT OFF)
if(SUZZA_BACKEND_VULKAN AND NOT PRODUCTION_BUILD)
	set(_SUZZA_EDITOR_DEFAULT ON)
endif()

option(SUZZA_ENABLE_EDITOR "构建编辑器 (当前仅支持 VULKAN 后端)" ${_SUZZA_EDITOR_DEFAULT})
# 如果开启编辑器但没有选择Vulkan后端即提示
if(SUZZA_ENABLE_EDITOR AND NOT SUZZA_BACKEND_VULKAN)
	message(FATAL_ERROR "编辑器暂不支持 ${SUZZA_RENDER_BACKEND} 后端, 请加 -DSUZZA_ENABLE_EDITOR=OFF")
endif()

# 选择器: 上层只允许链接这两个名字, 全项目禁止出现具体后端 target
add_library(Suzza_Render_Backend INTERFACE)
add_library(Suzza_Surface_Backend INTERFACE)
# --------------------------------------------------------


if (MSVC)
	add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/utf-8>)
	add_compile_options($<$<COMPILE_LANGUAGE:C>:/utf-8>)

	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

	string(REPLACE "/GR" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
	add_compile_options(/GR-)
else()
	add_compile_options(-mavx2 -mfma)

	add_compile_options(-fno-rtti)
endif()

# ---------------------- 生产环境变量配置 -----------------------
add_library(Suzza_Options INTERFACE)
if(PRODUCTION_BUILD)

	# 设置生产环境变量, 处于生产环境时为1
	# PRODUCTION_BUILD value is 1 WHEN IN PRODUCTION_BUILD
	target_compile_definitions(Suzza_Options INTERFACE PRODUCTION_BUILD=1)

else()
	# 非生产环境默认开启编辑器
	target_compile_definitions(Suzza_Options INTERFACE PRODUCTION_BUILD=0)

endif()

if(SUZZA_ENABLE_EDITOR)
	target_compile_definitions(Suzza_Options INTERFACE EDITOR)
endif()

if(SUZZA_BACKEND_D3D12)
	target_compile_definitions(Suzza_Options INTERFACE SUZZA_BACKEND_D3D12)
endif()
# -------------------------------------------------------------


# 源代码目录
set(SUZZA_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
# 资产输出目录
set(ASSETS_DIR "${CMAKE_BINARY_DIR}/assets")

if(SUZZA_BACKEND_VULKAN)
	find_package(Vulkan REQUIRED)
endif()


# 添加指定的第三方库
# 1. 优先链接第三方库
add_subdirectory(thirdparty/cgltf)
add_subdirectory(thirdparty/glfw)
add_subdirectory(thirdparty/glm)
if(SUZZA_ENABLE_EDITOR)
	add_subdirectory(thirdparty/imgui-docking)
endif()
add_subdirectory(thirdparty/stb_image)

add_subdirectory(tool/broadcast)
add_subdirectory(tool/imageloader)
add_subdirectory(tool/modelloader)

# 2. 链接核心共用必需库
add_subdirectory(shared)
add_subdirectory(src/core)

# 3. 链接子模块库
add_subdirectory(src/reflection)
add_subdirectory(src/surface)
add_subdirectory(src/engine)
add_subdirectory(src/platform)
add_subdirectory(src/render)
if(SUZZA_ENABLE_EDITOR)
	add_subdirectory(src/editor)
endif()
add_subdirectory(src/scene)


# ---------------------- Vulkan着色器源码编译 ------------------------
set(SHADERS_DIR "${CMAKE_SOURCE_DIR}/shaders")
# 输出spv存放目录，构建目录下生成，不污染源码
set(SHADER_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")

configure_file(
	${CMAKE_CURRENT_SOURCE_DIR}/config.h.in
	${PROJECT_BINARY_DIR}/shared/config.h
)

file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})

# 存储编译过的着色器文件列表
set(SHADER_SPV_FILES "")

if(SUZZA_BACKEND_VULKAN)
	# 着色器源文件列表
	set(SHADER_SOURCES
	    "shaders/simple_vertexshader.vert"
	    "shaders/simple_fragmentshader.frag"
	    "shaders/grid_vertexshader.vert"
	    "shaders/grid_fragmentshader.frag"
	)
	
	foreach(shader ${SHADER_SOURCES})
	    # 获取文件名
	    get_filename_component(shader_name ${shader} NAME)
	    set(spv_file ${SHADER_OUTPUT_DIR}/${shader_name}.spv)
	
	    add_custom_command(
	        OUTPUT ${spv_file}
	        MAIN_DEPENDENCY ${CMAKE_CURRENT_SOURCE_DIR}/${shader}
	        COMMAND Vulkan::glslc
				--target-env=vulkan1.2
	            ${CMAKE_CURRENT_SOURCE_DIR}/${shader}
	            -o ${spv_file}
	        COMMENT "Compiling shader ${shader_name}"
	        VERBATIM
	    )
	    list(APPEND SHADER_SPV_FILES ${spv_file})
	endforeach()
	
	# 自定义目标，触发着色器编译
	add_custom_target(shaders ALL
	    DEPENDS ${SHADER_SPV_FILES}
	)
elseif(SUZZA_BACKEND_D3D12)
	# 着色器源文件列表
	set(D3D12_SHADER_SOURCES
	    "shaders/d3d12/triangle.hlsl"
	    "shaders/d3d12/mesh.hlsl"
	)
	set(D3D12_SHADER_FILES "")

	foreach(shader ${D3D12_SHADER_SOURCES})
	    # 获取文件名
	    get_filename_component(shader_name ${shader} NAME)
	    set(dst_file ${SHADER_OUTPUT_DIR}/${shader_name})

		add_custom_command(
			OUTPUT ${dst_file}
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
				"${CMAKE_CURRENT_SOURCE_DIR}/${shader}"
				"${dst_file}"
			DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${shader}"
			COMMENT "Copying D3D12 shader ${shader_name}"
			VERBATIM
		)
		list(APPEND D3D12_SHADER_FILES ${dst_file})
	endforeach()
	
	# 自定义目标，触发着色器编译
	add_custom_target(shaders ALL DEPENDS ${D3D12_SHADER_FILES})
endif()
# -------------------------------------------------------------


# -------------------- 运行反射代码生成工具 ---------------------
set(REFLECT_FILE_DIR "${CMAKE_SOURCE_DIR}/tool/ReflectGenerated/generated")
set(SUZZA_SCENE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/src/scene")
set(COMPILE_COMMANDS_JSON_PATH "${CMAKE_BINARY_DIR}/compile_commands.json")
# exe文件路径
set(REFLECT_GENERATER_EXE "${CMAKE_SOURCE_DIR}/tool/ReflectGenerated/GENERATED_REFLECT_CODE_PROGRAM.exe")
set(REFLECT_STAMP "${CMAKE_BINARY_DIR}/reflect_gen.stamp")
# 用场景头文件当依赖，代替 compile_commands.json
file(GLOB_RECURSE SCENE_FILE_HEADERS CONFIGURE_DEPENDS
	"${SUZZA_SCENE_SOURCE_DIR}/*.h"
)

add_custom_command(
	OUTPUT ${REFLECT_STAMP}
	COMMAND ${REFLECT_GENERATER_EXE}
		${REFLECT_FILE_DIR}
		${SUZZA_SCENE_SOURCE_DIR}
		${COMPILE_COMMANDS_JSON_PATH}
	COMMAND ${CMAKE_COMMAND} -E touch ${REFLECT_STAMP}
	DEPENDS ${SCENE_FILE_HEADERS} ${REFLECT_GENERATER_EXE}
	COMMENT "Generate reflect file"
	VERBATIM
)

add_custom_target(GenerateReflectionCode
	DEPENDS ${REFLECT_STAMP}
	COMMENT "Waiting reflect code generated"
)
# -------------------------------------------------------------



# 将源代码添加到此项目的可执行文件。
add_executable("${CMAKE_PROJECT_NAME}" "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
set_property(TARGET "${CMAKE_PROJECT_NAME}" PROPERTY CXX_STANDARD 20)
# 让可执行程序依赖指定命令：编译app前 自动编译着色器, 生成反射代码
add_dependencies("${CMAKE_PROJECT_NAME}" shaders GenerateReflectionCode)



# ----------------------- 应用程序独立库 ------------------------
add_library(Suzza_Application)
target_sources(Suzza_Application PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}/src/SuzzaApplication.cpp"
)

target_include_directories(Suzza_Application PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(Suzza_Application PRIVATE
	Suzza_Scene_Moudle
)
# ------------------------------------------------------------


# ------------------------------------------------------------
# 反射生成目录被 gitignore，干净检出时不存在：configure 阶段先补一次，避免 glob 为空
if(NOT EXISTS "${REFLECT_STAMP}")
	file(MAKE_DIRECTORY "${REFLECT_FILE_DIR}")
	execute_process(
		COMMAND ${REFLECT_GENERATER_EXE}
			${REFLECT_FILE_DIR}
			${SUZZA_SCENE_SOURCE_DIR}
			${COMPILE_COMMANDS_JSON_PATH}
		RESULT_VARIABLE REFLECT_GEN_RESULT
	)
	if(REFLECT_GEN_RESULT)
		message(WARNING "反射代码预生成失败(退出码 ${REFLECT_GEN_RESULT})，将使用已有文件")
	endif()
endif()
# ------------------------------------------------------------


# ----------------------- 反射代码独立库 -----------------------
add_library(Suzza_Reflect_Generated)
file(GLOB_RECURSE GENERATED_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/tool/ReflectGenerated/generated/*.cpp"
)
target_sources(Suzza_Reflect_Generated PRIVATE ${GENERATED_SOURCES})

# 让反射代码独立库依赖指定命令: 生成反射代码
add_dependencies(Suzza_Reflect_Generated GenerateReflectionCode)

target_include_directories(Suzza_Reflect_Generated PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}/tool/ReflectGenerated/generated"
)

target_link_libraries(Suzza_Reflect_Generated PRIVATE
	glm
	Brocast_Delegate_Moudle

	Suzza_Render_Rhi

	Suzza_Shared_Moudle
	Suzza_Reflect_Moudle
)
# Suzza_Reflect_Generated 只需要 scene 和 render 模块的头文件
target_include_directories(Suzza_Reflect_Generated PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}/src/scene"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/render/scene"
)

# ------------------------------------------------------------

if(MSVC)
	
	target_compile_definitions("${CMAKE_PROJECT_NAME}" PUBLIC _CRT_SECURE_NO_WARNINGS)

	if(PRODUCTION_BUILD)
		set_target_properties("${CMAKE_PROJECT_NAME}"
		PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")		# Remove black console
	endif()

elseif(MINGW)	# Windows / MinGW GCC / Clang
	if(PRODUCTION_BUILD)
		target_link_options("${CMAKE_PROJECT_NAME}" PRIVATE
		-mwindows)
	endif()

elseif(APPLE OR UNIX)	# MacOS / Linux
	if(PRODUCTION_BUILD)
		target_link_options("${CMAKE_PROJECT_NAME}" PRIVATE
		-s)
	endif()

endif()

# ----------------------- 设置主cmake项目依赖 -----------------------
target_link_libraries("${CMAKE_PROJECT_NAME}" PRIVATE
	Suzza_Options
	Suzza_Render_Backend
	Suzza_Surface_Backend
	Suzza_Engine_Moudle
	Suzza_Platform_Moudle
	Suzza_Scene_Moudle
)
if(SUZZA_ENABLE_EDITOR)
	target_link_libraries("${CMAKE_PROJECT_NAME}" PRIVATE Suzza_UISurface_Moudle)
endif()

if(SUZZA_BACKEND_VULKAN)
	target_link_libraries("${CMAKE_PROJECT_NAME}" PRIVATE Suzza_UISurface_Stub)
endif()
# -----------------------------------------------------------------

# 拷贝资产文件目录
add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory
	   "${CMAKE_SOURCE_DIR}/assets"
	   $<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/assets	
)

# 拷贝着色器文件目录(保证发布包有着色器)
add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		"${SHADER_OUTPUT_DIR}"
		$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/shaders
)