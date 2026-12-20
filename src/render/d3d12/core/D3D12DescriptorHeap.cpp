#include "D3D12DescriptorHeap.h"
#include "macros/DrawingConfigMacro.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	D3D12DescriptorHeap::~D3D12DescriptorHeap()
	{
	}

	bool D3D12DescriptorHeap::Init()
	{
		CHECK_BOOL(CreateRTVHeap());

		return true;
	}

	void D3D12DescriptorHeap::Destroy()
	{
		m_RTVDescriptorHeap.Reset();
	}

	bool D3D12DescriptorHeap::CreateRTVHeap()
	{
		if (!m_deviceContext.DeviceValid())
		{
			SUZZA_LOG_ERROR("设备不合法, 创建RTV描述符堆失败!");
			return false;
		}

		D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		heapDesc.NumDescriptors = MAX_FRAMES_IN_FLIGHT;
		heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		
		if (FAILED(m_deviceContext.device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_RTVDescriptorHeap))))
		{
			SUZZA_LOG_ERROR("创建RTV描述符堆失败!");
			return false;
		}

		return true;
	}
}