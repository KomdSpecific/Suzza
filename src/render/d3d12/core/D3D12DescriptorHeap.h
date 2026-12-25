#pragma once

#include "SuzzaTypes.h"
#include "D3D12DeviceContext.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

namespace suz
{
	class D3D12DescriptorHeap
	{
	public:
		D3D12DescriptorHeap(const D3D12DeviceContext& Context) : m_deviceContext(Context) {}
		~D3D12DescriptorHeap();

		bool Init();
		void Destroy();

	private:
		bool CreateRTVHeap();
		bool CreateDSVHeap();
		bool CreateSRVHeap();

		D3D12DeviceContext m_deviceContext{};

		ComRef<ID3D12DescriptorHeap> m_RTVDescriptorHeap = nullptr;				// 渲染目标描述符堆
		ComRef<ID3D12DescriptorHeap> m_DSVDescriptorHeap = nullptr;				// 深度模板描述符堆

		ComRef<ID3D12DescriptorHeap> m_SRVDescriptorHeap = nullptr;				// 着色器资源视图描述符堆(归属CBV_SRV_UAV一类)
		uint32 m_SRVDescriptorSize = 0;
		D3D12_CPU_DESCRIPTOR_HANDLE m_SRVCPUHandleBase{};
		D3D12_GPU_DESCRIPTOR_HANDLE m_SRVGPUHandleBase{};

	public:
		inline ID3D12DescriptorHeap* GetRTVDescriptorHeap() { return m_RTVDescriptorHeap.Get(); }
		inline ID3D12DescriptorHeap* GetDSVDescriptorHeap() { return m_DSVDescriptorHeap.Get(); }
		inline ID3D12DescriptorHeap* GetSRVDescriptorHeap() { return m_SRVDescriptorHeap.Get(); }

		inline const D3D12_CPU_DESCRIPTOR_HANDLE& GetSRVCPUHandleBase() const { return m_SRVCPUHandleBase; }
		inline D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUHandle(uint32 Index) const
		{
			D3D12_CPU_DESCRIPTOR_HANDLE handle = m_SRVCPUHandleBase;
			handle.ptr += static_cast<SIZE_T>(m_SRVDescriptorSize) * Index;
			return handle;
		}

		inline const D3D12_GPU_DESCRIPTOR_HANDLE& GetSRVGPUHandleBase() const { return m_SRVGPUHandleBase; }
		inline D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUHandle(uint32 Index) const
		{
			D3D12_GPU_DESCRIPTOR_HANDLE handle = m_SRVGPUHandleBase;
			handle.ptr += static_cast<SIZE_T>(m_SRVDescriptorSize) * Index;
			return handle;
		}
	};
}