#pragma once

#include "RenderBackendInfo.h"

namespace suz
{
	class IRenderDevice;

	/* 创建后端所需的全部信息 */
	struct RenderDeviceDesc
	{
		ERenderBackend enumBackend = ERenderBackend::VULKAN;
		void* windowHandle = nullptr;
		uint32 width = 0;
		uint32 height = 0;
		bool bEditor = false;
		bool bEnableValidation = false;
	};

	IRenderDevice* CreateRenderDevice(const RenderDeviceDesc& Desc);
}