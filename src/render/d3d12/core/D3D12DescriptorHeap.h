#pragma once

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

		D3D12DeviceContext m_deviceContext{};

		ComRef<ID3D12DescriptorHeap> m_RTVDescriptorHeap = nullptr;

	public:
		inline ID3D12DescriptorHeap* GetRTVDescriptorHeap() { return m_RTVDescriptorHeap.Get(); }
	};
}