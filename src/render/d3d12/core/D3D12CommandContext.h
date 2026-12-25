#pragma once

#include "SuzzaTypes.h"
#include "macros/DrawingConfigMacro.h"
#include "D3D12DeviceContext.h"

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#define NO_WORKING_FENCE_VALUE 0

namespace suz
{
	class D3D12CommandContext
	{
	public:
		D3D12CommandContext(const D3D12DeviceContext& Context) : m_deviceContext(Context) {}
		~D3D12CommandContext();

		bool Init();
		void Destroy();

		void WaitForFenceValue(uint32 Index);
		void WaitAllFenceValue();

		void WaitQueueIdle(ID3D12CommandQueue* CommandQueue);

		uint64 SignalFence(ID3D12CommandQueue* CommandQueue, uint32 Index);

#pragma region SINGLE_COMMANDLIST
		ID3D12GraphicsCommandList* BeginSingleGraphicsCommandList();
		void EndSingleGraphicsCommandList(ID3D12GraphicsCommandList* CommandList);

#pragma endregion

	private:
		bool CreateCommandAllocator();
		bool CreateGraphicsCommandList();
		bool CreateFence();

		bool IsFenceDone(uint64 Completed, uint64 Value);

		D3D12DeviceContext m_deviceContext{};

		Array<ComRef<ID3D12CommandAllocator>, MAX_FRAMES_IN_FLIGHT> m_commandAllocator{};
		Array<ComRef<ID3D12GraphicsCommandList>, MAX_FRAMES_IN_FLIGHT> m_graphicsCommandList{};

		ComRef<ID3D12Fence> m_fence = nullptr;
		HANDLE m_fenceEvent = nullptr;
		Array<uint64, MAX_FRAMES_IN_FLIGHT> m_fenceValues{};
		uint64 m_fenceNextValue = 0;

		ComRef<ID3D12CommandAllocator> m_uploadCommandAllocator = nullptr;				// 加载资源专属命令分配器
		/* 加载资源专属围栏和事件 */
		ComRef<ID3D12Fence> m_uploadFence = nullptr;
		HANDLE m_uploadFenceEvent = nullptr;
		uint64 m_nextUploadFenceValue = 0;

	public:
		inline bool ReSetCurrentCommandAllocator(uint32 Index) { return SUCCEEDED(m_commandAllocator[Index]->Reset()); }
		inline ID3D12CommandAllocator* GetCurrentCommandAllocator(uint32 Index) { return m_commandAllocator[Index].Get(); }

		inline ID3D12GraphicsCommandList* GetCurrnetGraphicsCommandList(uint32 Index) { return m_graphicsCommandList[Index].Get(); }

		inline uint64 GetCurrnetFenceValue(uint32 Index) { return m_fenceValues[Index]; }
	};
}