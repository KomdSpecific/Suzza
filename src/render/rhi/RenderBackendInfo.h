#pragma once

#include "RhiTypes.h"

namespace suz
{
	enum class ERenderBackend : uint8
	{
		VULKAN = 0,
		D3D12 = 1,
		COUNT
	};

	inline const char* ToString(ERenderBackend Backend)
	{
		switch (Backend)
		{
		case suz::ERenderBackend::VULKAN:
			return "VULKAN";

		case suz::ERenderBackend::D3D12:
			return "D3D12";

		default:
			return "UNKNOWN";
		}
	}

	/* 编译期默认后端 */
#ifdef SUZZA_BACKEND_D3D12
#define SUZZA_RENDER_BACKEND ERenderBackend::D3D12
#else
#define SUZZA_RENDER_BACKEND ERenderBackend::VULKAN
#endif

	struct RenderBackendInfo
	{
		const char* backendName = "None";

		/* 图形 API 原生的实例/设备/队列 */
		void* instance = nullptr;
		void* physicalDevice = nullptr;
		void* device = nullptr;
		uint32 graphicsFamilyIndex = 0;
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