#include "RenderDeviceFactory.h"
#include "D3D12RenderDevice.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	IRenderDevice* CreateRenderDevice(const RenderDeviceDesc& Desc)
	{
		if (Desc.enumBackend != ERenderBackend::D3D12)
		{
			SUZZA_LOG_ERROR("当前构建不含 ", ToString(Desc.enumBackend), " 后端!");
			return nullptr;
		}

		D3D12RenderDevice* renderDevice = new D3D12RenderDevice();
		if (!renderDevice->Init(Desc))
		{
			SUZZA_LOG_ERROR("D3D12后端创建失败!");
			delete renderDevice;
			return nullptr;
		}

		// TODO: 编辑器UI的d3d12实现

		IRenderDevice* device = renderDevice;
		return device;
	}
}