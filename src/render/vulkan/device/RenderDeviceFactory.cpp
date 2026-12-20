#include "RenderDeviceFactory.h"
#include "VulkanRenderDevice.h"
#include "UIVulkanImpl.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	IUIVulkanImpl* CreateUIVulkanImpl();

	IRenderDevice* CreateRenderDevice(const RenderDeviceDesc& Desc)
	{
		if (Desc.enumBackend != ERenderBackend::VULKAN)
		{
			SUZZA_LOG_ERROR("当前构建不含 ", ToString(Desc.enumBackend), " 后端!");
			return nullptr;
		}

		VulkanRenderDevice* vkRenderDevice = new VulkanRenderDevice();
		if (!vkRenderDevice->Init(Desc))
		{
			SUZZA_LOG_ERROR("Vulkan设备后端初始化失败!");
			delete vkRenderDevice;
			return nullptr;
		}

		/* 不创建编辑器, 默认调用Stub空实现 */
		if (!Desc.bEditor)
		{
			vkRenderDevice->SetUIVulkanImpl(CreateUIVulkanImpl());
		}

		IRenderDevice* renderDevice = vkRenderDevice;
		return renderDevice;
	}
}