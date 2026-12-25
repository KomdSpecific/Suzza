#include "D3D12CommandContext.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	D3D12CommandContext::~D3D12CommandContext()
	{
	}

	bool D3D12CommandContext::Init()
	{
		if (!m_deviceContext.DeviceValid())
		{
			SUZZA_LOG_ERROR("设备不合法, D3D12CommandContext初始化失败!");
			return false;
		}

		CHECK_BOOL(CreateCommandAllocator());
		CHECK_BOOL(CreateGraphicsCommandList());
		CHECK_BOOL(CreateFence());

		return true;
	}

	void D3D12CommandContext::Destroy()
	{
		if (m_uploadFenceEvent)
		{
			CloseHandle(m_uploadFenceEvent);
			m_uploadFenceEvent = nullptr;
		}
		m_uploadFence.Reset();

		if (m_fenceEvent)
		{
			CloseHandle(m_fenceEvent);
			m_fenceEvent = nullptr;
		}
		m_fence.Reset();
		
		for (auto& graphicsList : m_graphicsCommandList)
		{
			if (!graphicsList) continue;
			graphicsList.Reset();
		}
		for (auto& command : m_commandAllocator)
		{
			if (!command) continue;
			command.Reset();
		}

		if (m_uploadCommandAllocator)
		{
			m_uploadCommandAllocator.Reset();
		}
	}

	void D3D12CommandContext::WaitForFenceValue(uint32 Index)
	{
		if (Index >= m_fenceValues.size())
			return;
		const uint64 value = m_fenceValues[Index];

		/* 围栏值为零代表该槽未提交GPU工作 */
		if (value == NO_WORKING_FENCE_VALUE)
			return;

		uint64 completed = static_cast<uint64>(m_fence->GetCompletedValue());
		if (IsFenceDone(completed, value))
			return;

		m_fence->SetEventOnCompletion(value, m_fenceEvent);
		WaitForSingleObject(m_fenceEvent, INFINITE);
	}

	void D3D12CommandContext::WaitAllFenceValue()
	{
		for (usize frameIndex = 0; frameIndex < MAX_FRAMES_IN_FLIGHT; frameIndex++)
		{
			WaitForFenceValue(frameIndex);
		}
	}

	void D3D12CommandContext::WaitQueueIdle(ID3D12CommandQueue* CommandQueue)
	{
		if (!CommandQueue || !m_fence || !m_fenceEvent)
			return;

		const uint64 value = ++m_fenceNextValue;
		if (FAILED(CommandQueue->Signal(m_fence.Get(), value)))
		{
			SUZZA_LOG_ERROR("发送围栏信号值失败!");
			return;
		}

		if (IsFenceDone(m_fence->GetCompletedValue(), value))
			return;

		m_fence->SetEventOnCompletion(value, m_fenceEvent);
		WaitForSingleObject(m_fenceEvent, INFINITE);
	}

	uint64 D3D12CommandContext::SignalFence(ID3D12CommandQueue* CommandQueue, uint32 Index)
	{
		if (!CommandQueue || Index >= MAX_FRAMES_IN_FLIGHT || !m_fence)
			return NO_WORKING_FENCE_VALUE;

		const uint64 value = ++m_fenceNextValue;
		if (FAILED(CommandQueue->Signal(m_fence.Get(), value)))
		{
			SUZZA_LOG_ERROR("发送围栏信号值失败!");
			return NO_WORKING_FENCE_VALUE;
		}

		/* 缓存当前飞行帧的围栏值 */
		m_fenceValues[Index] = value;
		return value;
	}

	ID3D12GraphicsCommandList* D3D12CommandContext::BeginSingleGraphicsCommandList()
	{
		if (FAILED(m_uploadCommandAllocator->Reset()))
		{
			SUZZA_LOG_ERROR("重置一次性命令分配器失败!");
			return nullptr;
		}

		ID3D12GraphicsCommandList* commandList = nullptr;
		if (FAILED(m_deviceContext.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
			m_uploadCommandAllocator.Get(), nullptr, IID_PPV_ARGS(&commandList))))
		{
			SUZZA_LOG_ERROR("创建一次性图形命令列表失败!");
			return nullptr;
		}

		return commandList;
	}

	void D3D12CommandContext::EndSingleGraphicsCommandList(ID3D12GraphicsCommandList* CommandList)
	{
		if (!CommandList)
			return;

		if (FAILED(CommandList->Close()))
		{
			SUZZA_LOG_ERROR("关闭一次性图形命令列表失败!");
			CommandList->Release();
			return;
		}

		/* 提交命令列表 */
		ID3D12CommandList* commandLists[] = { CommandList };
		m_deviceContext.directQueue->ExecuteCommandLists(1, commandLists);

		const uint64 value = ++m_nextUploadFenceValue;
		if (FAILED(m_deviceContext.directQueue->Signal(m_uploadFence.Get(), value)))
		{
			SUZZA_LOG_ERROR("队列发送围栏信号值失败!");
			CommandList->Release();
			return;
		}

		if (!IsFenceDone(m_uploadFence->GetCompletedValue(), value))
		{
			m_uploadFence->SetEventOnCompletion(value, m_uploadFenceEvent);
			WaitForSingleObject(m_uploadFenceEvent, INFINITE);
		}

		/* 释放图形命令列表 */
		CommandList->Release();
	}

	bool D3D12CommandContext::CreateCommandAllocator()
	{
		/* 创建命令分配器(每帧分配一个) */
		for (usize frameIndex = 0; frameIndex < MAX_FRAMES_IN_FLIGHT; frameIndex++)
		{
			if (FAILED(m_deviceContext.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_commandAllocator[frameIndex]))))
			{
				SUZZA_LOG_ERROR("创建命令分配器失败!");
				return false;
			}
		}

		if (FAILED(m_deviceContext.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_uploadCommandAllocator))))
		{
			SUZZA_LOG_ERROR("创建加载资源专属命令分配器失败!");
			return false;
		}

		return true;
	}

	bool D3D12CommandContext::CreateGraphicsCommandList()
	{
		for (usize frameIndex = 0; frameIndex < MAX_FRAMES_IN_FLIGHT; frameIndex++)
		{
			if (FAILED(m_deviceContext.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
				m_commandAllocator[frameIndex].Get(), nullptr, IID_PPV_ARGS(&m_graphicsCommandList[frameIndex]))))
			{
				SUZZA_LOG_ERROR("创建命令列表失败!");
				return false;
			}

			m_graphicsCommandList[frameIndex]->Close();
		}

		return true;
	}

	bool D3D12CommandContext::CreateFence()
	{
		/* 创建主渲染默认围栏并设定初始值为0 */
		if (FAILED(m_deviceContext.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence))))
		{
			SUZZA_LOG_ERROR("创建围栏失败!");
			return false;
		}
		if ((m_fenceEvent = CreateEventEx(nullptr, nullptr, FALSE, EVENT_ALL_ACCESS)) == nullptr)
		{
			SUZZA_LOG_ERROR("创建事件失败!");
			return false;
		}

		memset(m_fenceValues.data(), NO_WORKING_FENCE_VALUE, sizeof(uint64) * m_fenceValues.size());
		m_fenceNextValue = 0;

		/* 创建加载资源专属围栏并设定初始值为0 */
		if (FAILED(m_deviceContext.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_uploadFence))))
		{
			SUZZA_LOG_ERROR("创建围栏失败!");
			return false;
		}
		if ((m_uploadFenceEvent = CreateEventEx(nullptr, nullptr, FALSE, EVENT_ALL_ACCESS)) == nullptr)
		{
			SUZZA_LOG_ERROR("创建事件失败!");
			return false;
		}

		m_nextUploadFenceValue = 0;

		return true;
	}

	bool D3D12CommandContext::IsFenceDone(uint64 Completed, uint64 Value)
	{
		return (Completed - Value) < (1ULL << 63);
	}
}