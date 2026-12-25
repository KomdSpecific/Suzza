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
		if (!m_deviceContext.DeviceValid())
		{
			SUZZA_LOG_ERROR("设备不合法, 创建描述符堆失败!");
			return false;
		}

		CHECK_BOOL(CreateRTVHeap());
		CHECK_BOOL(CreateDSVHeap());
		CHECK_BOOL(CreateSRVHeap());

		return true;
	}

	void D3D12DescriptorHeap::Destroy()
	{
		if (m_RTVDescriptorHeap)
		{
			m_RTVDescriptorHeap.Reset();
		}
		if (m_DSVDescriptorHeap)
		{
			m_DSVDescriptorHeap.Reset();
		}
		if (m_SRVDescriptorHeap)
		{
			m_SRVDescriptorHeap.Reset();
		}
	}

	bool D3D12DescriptorHeap::CreateRTVHeap()
	{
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

	bool D3D12DescriptorHeap::CreateDSVHeap()
	{
		D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		heapDesc.NumDescriptors = 1;
		heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

		if (FAILED(m_deviceContext.device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_DSVDescriptorHeap))))
		{
			SUZZA_LOG_ERROR("创建DSV描述符堆失败!");
			return false;
		}

		return true;
	}

	bool D3D12DescriptorHeap::CreateSRVHeap()
	{
		D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
		heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		heapDesc.NumDescriptors = MAX_SAMPLED_TEXTURE_IMAGES_SLOTS;
		heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

		if (FAILED(m_deviceContext.device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&m_SRVDescriptorHeap))))
		{
			SUZZA_LOG_ERROR("创建SRV描述符堆失败!");
			return false;
		}

		m_SRVDescriptorSize = m_deviceContext.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
		m_SRVCPUHandleBase = m_SRVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		m_SRVGPUHandleBase = m_SRVDescriptorHeap->GetGPUDescriptorHandleForHeapStart();

		return true;
	}
}