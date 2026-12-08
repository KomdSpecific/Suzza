#pragma once

#include "VulkanResourceManager.h"
#include "ModelResourceManager.h"
#include "ImageLoaderManager.h"
#include "ModelLoaderManager.h"
#include "ReflectionInfo.h"

namespace suz
{
	struct EngineServices
	{
		/* Vulkan资源管理器, 负责管理Vulkan的资源(交换链、管线、缓冲区等)生命周期 */
		VulkanResourceManager vulkanResourceManager = {};
		/* 网格资源管理器 */
		MeshResourceManager meshResourceManager = {};
		/* 材质资源管理器 */
		MaterialResourceManager materialResourceManager = {};
		/* 图像加载管理器 */
		ImageLoaderManager imageLoaderManager = {};
		/* 模型加载管理器 */
		ModelLoaderManager modelLoaderManager = {};
		/* 图像Bindless插槽管理器 */
		BindlessSlotsAllocator bindlessSlotsAllocator = {};
		/* 反射系统, 负责注册全局元数据 */
		ReflectionSystem reflectionSystem = {};
	};
}