#include "RenderDeviceFactory.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	IRenderDevice* CreateRenderDevice(const RenderDeviceDesc& Desc)
	{
		SUZZA_LOG_ERROR("D3D12 后端尚未实现, 当前请求: %s", ToString(Desc.enumBackend));
		return nullptr;
	}
}