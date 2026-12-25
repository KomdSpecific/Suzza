#include "D3D12SwapChain.h"
#include "functionLibrary/D3D12FunctionLibrary.h"

#include "debug/SuzzaLog.h"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

namespace suz
{
	D3D12SwapChain::~D3D12SwapChain()
	{
	}

	bool D3D12SwapChain::Init(GLFWwindow* Window, ID3D12DescriptorHeap* RTVDescriptorHeap, ID3D12DescriptorHeap* DSVDescriptorHeap)
	{
		CHECK_BOOL(CreateSwapChain(Window));
		CHECK_BOOL(CreateRenderTargetResource(RTVDescriptorHeap));
		CHECK_BOOL(CreateDepthResource(DSVDescriptorHeap));

		return true;
	}

	void D3D12SwapChain::Destroy()
	{
		if (m_depthBuffer)
		{
			m_depthBuffer.Reset();
		}
		for (auto& renderTarget : m_renderTarget)
		{
			if (!renderTarget) continue;
			renderTarget.Reset();
		}
		if (m_swapChain)
		{
			m_swapChain.Reset();
		}
	}

	bool D3D12SwapChain::ReCreate(int Width, int Height, ID3D12DescriptorHeap* RTVDescriptorHeap, ID3D12DescriptorHeap* DSVDescriptorHeap)
	{
		if (m_depthBuffer)
		{
			m_depthBuffer.Reset();
		}
		for (auto& renderTarget : m_renderTarget)
		{
			if (!renderTarget) continue;
			renderTarget.Reset();
		}

		CHECK_BOOL(ReCreateSwapChain(Width, Height));
		CHECK_BOOL(ReCreateRenderTargetResource(RTVDescriptorHeap));

		return CreateDepthResource(DSVDescriptorHeap);
	}

	void D3D12SwapChain::TransitionRenderTarget(ID3D12GraphicsCommandList* CommandList, uint32 Index, D3D12_RESOURCE_STATES NewState)
	{
		if (!CommandList || Index >= MAX_FRAMES_IN_FLIGHT)
			return;
		if (m_renderTargetStates[Index] == NewState)
			return;

		D3D12_RESOURCE_BARRIER barrier{};
		barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
		barrier.Transition.pResource = m_renderTarget[Index].Get();
		barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		barrier.Transition.StateBefore = m_renderTargetStates[Index];
		barrier.Transition.StateAfter = NewState;

		CommandList->ResourceBarrier(1, &barrier);
		m_renderTargetStates[Index] = NewState;
	}

	bool D3D12SwapChain::Present(uint32 SyncInterval)
	{
		if (!m_swapChain)
			return false;

		if (FAILED(m_swapChain->Present(SyncInterval, 0)))
		{
			SUZZA_LOG_ERROR("呈现交换链失败!");
			return false;
		}
		return true;
	}

	bool D3D12SwapChain::CreateSwapChain(GLFWwindow* Window)
	{
		if (!Window) return false;

		HWND hwnd = glfwGetWin32Window(Window);
		int width = 0, height = 0;
		glfwGetFramebufferSize(Window, &width, &height);

		DXGI_SWAP_CHAIN_DESC1 desc{};
		desc.BufferCount = MAX_FRAMES_IN_FLIGHT;
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.Width = static_cast<UINT>(width);
		desc.Height = static_cast<UINT>(height);
		desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		desc.SampleDesc.Count = 1;

		ComRef<IDXGISwapChain1> swapChain;
		HRESULT result = m_deviceContext.factory->CreateSwapChainForHwnd(
			m_deviceContext.directQueue,
			hwnd,
			&desc,
			nullptr,
			nullptr,
			&swapChain
		);
		if (result < 0)
		{
			SUZZA_LOG_ERROR("创建交换链失败!");
			return false;
		}

		if (FAILED(swapChain.As(&m_swapChain)))
		{
			SUZZA_LOG_ERROR("驱动不支持所需的交换链!");
			return false;
		}

		m_swapChainExtent = { static_cast<uint32>(width),static_cast<uint32>(height) };

		return true;
	}

	bool D3D12SwapChain::CreateRenderTargetResource(ID3D12DescriptorHeap* RTVDescriptorHeap)
	{
		/* 1. 拿到RTV描述符堆的步长 */
		m_RTVDescriptorSize = m_deviceContext.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

		/* 2. 拿到描述符的段起始位置句柄 */
		m_RTVHandleBase = RTVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		D3D12_CPU_DESCRIPTOR_HANDLE handle = m_RTVHandleBase;

		/* 3. 给交换链每个backbuffer创建RTV, 填充到描述符堆段中 */
		for (usize frameIndex = 0; frameIndex < MAX_FRAMES_IN_FLIGHT; frameIndex++)
		{
			if (FAILED(m_swapChain->GetBuffer(frameIndex, IID_PPV_ARGS(&m_renderTarget[frameIndex]))))
			{
				SUZZA_LOG_ERROR("绑定交换链渲染目标失败!");
				return false;
			}

			/* 写入RTV描述符到描述符堆的指定位置 */
			m_deviceContext.device->CreateRenderTargetView(m_renderTarget[frameIndex].Get(), nullptr, handle);

			/* 偏移到下一个描述符 */
			handle.ptr += m_RTVDescriptorSize;

			/* 交换链 backbuffer 初始状态是 PRESENT */
			m_renderTargetStates[frameIndex] = D3D12_RESOURCE_STATE_PRESENT;
		}

		return true;
	}

	bool D3D12SwapChain::CreateDepthResource(ID3D12DescriptorHeap* DSVDescriptorHeap)
	{
		m_DSVDescriptorSize = m_deviceContext.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
		m_DSVCPUHandleBase = DSVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();

		/* 设置深度资源清除值 */
		D3D12_CLEAR_VALUE depthClear{};
		depthClear.Format = DXGI_FORMAT_D32_FLOAT;
		depthClear.DepthStencil.Depth = 1.0f;
		depthClear.DepthStencil.Stencil = 0;

		D3D12FunctionLibrary::CreateResource(
			m_deviceContext.device,
			m_swapChainExtent.width, m_swapChainExtent.height,
			D3D12_RESOURCE_DIMENSION_TEXTURE2D,
			DXGI_FORMAT_D32_FLOAT,
			D3D12_TEXTURE_LAYOUT_UNKNOWN,
			D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,
			D3D12_HEAP_TYPE_DEFAULT,						// GPU本地内存(Local Memory)
			D3D12_RESOURCE_STATE_DEPTH_WRITE,
			&depthClear,
			m_depthBuffer.ReleaseAndGetAddressOf()
		);
		CHECK_BOOL(m_depthBuffer);

		/* 创建深度模板视图(DSV) */
		D3D12_DEPTH_STENCIL_VIEW_DESC stencilDesc{};
		stencilDesc.Format = DXGI_FORMAT_D32_FLOAT;
		stencilDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
		stencilDesc.Flags = D3D12_DSV_FLAG_NONE;

		m_deviceContext.device->CreateDepthStencilView(
			m_depthBuffer.Get(),
			&stencilDesc,
			m_DSVCPUHandleBase
		);

		return true;
	}

	bool D3D12SwapChain::ReCreateSwapChain(int Width, int Height)
	{
		if (Width == 0 || Height == 0)
			return true;

		/* 2. 销毁旧的渲染目标 */
		for (auto& renderTarget : m_renderTarget)
		{
			renderTarget.Reset();
		}

		/* 3. 重建交换链 */
		HRESULT result = m_swapChain->ResizeBuffers(
			MAX_FRAMES_IN_FLIGHT,
			static_cast<UINT>(Width),
			static_cast<UINT>(Height),
			DXGI_FORMAT_R8G8B8A8_UNORM,
			0
		);
		if (result < 0)
		{
			SUZZA_LOG_ERROR("重建交换链失败!");
			return false;
		}

		m_swapChainExtent = { static_cast<uint32>(Width),static_cast<uint32>(Height) };

		return true;
	}

	bool D3D12SwapChain::ReCreateRenderTargetResource(ID3D12DescriptorHeap* RTVDescriptorHeap)
	{
		/* 重新获取handle 重建RTV 重置资源状态 */
		m_RTVHandleBase = RTVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
		D3D12_CPU_DESCRIPTOR_HANDLE handle = m_RTVHandleBase;

		for (usize frameIndex = 0; frameIndex < MAX_FRAMES_IN_FLIGHT; frameIndex++)
		{
			if (FAILED(m_swapChain->GetBuffer(frameIndex, IID_PPV_ARGS(&m_renderTarget[frameIndex]))))
			{
				SUZZA_LOG_ERROR("重新绑定交换链渲染目标失败!");
				return false;
			}

			m_deviceContext.device->CreateRenderTargetView(m_renderTarget[frameIndex].Get(), nullptr, handle);

			handle.ptr += m_RTVDescriptorSize;

			m_renderTargetStates[frameIndex] = D3D12_RESOURCE_STATE_PRESENT;
		}

		return true;
	}
}