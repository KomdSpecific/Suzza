#pragma once

#include "RhiTypes.h"

namespace suz
{
	struct RenderBackendInfo
	{
		const char* backendName = "None";

		/* 图形 API 原生的实例/设备/队列 */
		void* instance = nullptr;
		void* physicalDevice = nullptr;
		void* device = nullptr;
		void* graphicsQueue = nullptr;

		/* ImGui 后端初始化资源 */
		void* mainRenderPass = nullptr;
		void* commandPool = nullptr;
		uint32 apiVersion = 0;
		uint32 imageCount = 0;
		RhiExtent2D swapChainExtent = { 0,0 };
		ERhiFormat swapChainFormat = ERhiFormat::RHI_UNDEFINED;
		ERhiFormat depthImageFormat = ERhiFormat::RHI_UNDEFINED;
		bool bDynamicRendering = false;

		/* 不透明管线句柄, 只有渲染后端能解释 */
		void* defaultPipelineLayout = nullptr;
		void* defaultPipeline = nullptr;
		void* gridPipeline = nullptr;
		void* sceneViewportPipeline = nullptr;
		void* sceneViewportGridPipeline = nullptr;
	};
}