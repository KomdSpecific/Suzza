#pragma once

#include "SuzzaTypes.h"
#include "D3D12DeviceContext.h"
#include "macros/DrawingConfigMacro.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

struct GLFWwindow;

namespace suz
{
	struct D3D12SwapChainExtent
	{
		uint32 width = 0;
		uint32 height = 0;
	};

	class D3D12SwapChain
	{
	public:
		D3D12SwapChain(const D3D12DeviceContext& Context) : m_deviceContext(Context) {}
		~D3D12SwapChain();

		bool Init(GLFWwindow* Window, ID3D12DescriptorHeap* RTVDescriptorHeap, ID3D12DescriptorHeap* DSVDescriptorHeap);
		void Destroy();

		bool ReCreate(int Width, int Height, ID3D12DescriptorHeap* RTVDescriptorHeap, ID3D12DescriptorHeap* DSVDescriptorHeap);

		void TransitionRenderTarget(ID3D12GraphicsCommandList* CommandList, uint32 Index, D3D12_RESOURCE_STATES NewState);

		bool Present(uint32 SyncInterval = 1);

	private:
		bool CreateSwapChain(GLFWwindow* Window);
		bool CreateRenderTargetResource(ID3D12DescriptorHeap* RTVDescriptorHeap);
		bool CreateDepthResource(ID3D12DescriptorHeap* DSVDescriptorHeap);

		bool ReCreateSwapChain(int Width, int Height);
		bool ReCreateRenderTargetResource(ID3D12DescriptorHeap* RTVDescriptorHeap);

		D3D12DeviceContext m_deviceContext{};

		ComRef<IDXGISwapChain3> m_swapChain = nullptr;
		D3D12SwapChainExtent m_swapChainExtent = { 0,0 };

		/* RTV(RenderTargetView) */
		uint32 m_RTVDescriptorSize = 0;
		D3D12_CPU_DESCRIPTOR_HANDLE m_RTVHandleBase{};
		Array<ComRef<ID3D12Resource>, MAX_FRAMES_IN_FLIGHT> m_renderTarget{};			// 交换链的RTV渲染目标
		Array<D3D12_RESOURCE_STATES, MAX_FRAMES_IN_FLIGHT> m_renderTargetStates{};

		/* DSV(DepthStencilView) */
		uint32 m_DSVDescriptorSize = 0;
		ComRef<ID3D12Resource> m_depthBuffer = nullptr;
		D3D12_CPU_DESCRIPTOR_HANDLE m_DSVCPUHandleBase{};

	public:
		inline IDXGISwapChain3* GetSwapChain() { return m_swapChain.Get(); }
		inline const D3D12SwapChainExtent& GetSwapChainExtent() { return m_swapChainExtent; }

		inline const D3D12_CPU_DESCRIPTOR_HANDLE& GetRTVHandleBase() const { return m_RTVHandleBase; }
		inline D3D12_CPU_DESCRIPTOR_HANDLE GetRTVHandle(uint32 Index) const
		{
			D3D12_CPU_DESCRIPTOR_HANDLE handle = m_RTVHandleBase;
			handle.ptr += static_cast<SIZE_T>(m_RTVDescriptorSize) * Index;
			return handle;
		}
		inline ID3D12Resource* GetCurrentRenderTarget(uint32 Index) { return m_renderTarget[Index].Get(); }

		inline const D3D12_CPU_DESCRIPTOR_HANDLE& GetDSVHandleBase() const { return m_DSVCPUHandleBase; }
	};
}