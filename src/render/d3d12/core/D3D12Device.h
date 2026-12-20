#pragma once

#include "SuzzaTypes.h"
#include "D3D12DeviceContext.h"

#include <mutex>

#include <d3d12.h>
#include <dxgi1_6.h>
#include <dxgidebug.h>
#include <wrl.h>

namespace suz
{
	class D3D12Device
	{
	public:
		D3D12Device() = default;
		~D3D12Device();

		bool Init();
		void Destroy();

		void DumpDXGIMessages();

		static const char* DXGISeverityToString(DXGI_INFO_QUEUE_MESSAGE_SEVERITY Severity);
		static const char* DXGICategoryToString(DXGI_INFO_QUEUE_MESSAGE_CATEGORY Category);

	private:
		bool InitDebugInterface();
		bool CreateD3D12Factory();
		bool SelectD3D12Adapter();
		bool CreateDevice();
		bool CreateDirectQueue();

		bool RegisterD3D12DebugMessageCallback();
		void UnRegisterD3D12DebugMessageCallback();

		void EnableDXGIDebug();

		static void CALLBACK DebugMessageCallback(
			D3D12_MESSAGE_CATEGORY Category,
			D3D12_MESSAGE_SEVERITY Severity,
			D3D12_MESSAGE_ID ID,
			LPCSTR pDescription,
			void* pContext
		);

		static const char* D3D12SeverityToString(D3D12_MESSAGE_SEVERITY Severity);
		static const char* D3D12CategoryToString(D3D12_MESSAGE_CATEGORY Category);

		ComRef<ID3D12Debug> m_d3d12Debug = nullptr;
		ComRef<IDXGIDebug1> m_dxgiDebug = nullptr;

		ComRef<IDXGIFactory6> m_factory = nullptr;
		ComRef<IDXGIAdapter1> m_adapter = nullptr;
		ComRef<ID3D12Device> m_device = nullptr;
		ComRef<ID3D12CommandQueue> m_directQueue = nullptr;

		ComRef<ID3D12InfoQueue1> m_debugInfoQueue = nullptr;
		DWORD m_d3d12CallbackCookie = 0;							// 保存Cookie 用于注销回调函数

		ComRef<IDXGIInfoQueue> m_dxgiInfoQueue = nullptr;

		inline static std::mutex m_d3dDebugLogMtx;

	public:
		inline IDXGIFactory6* GetFactory() { return m_factory.Get(); }
		inline IDXGIAdapter1* GetAdapter() { return m_adapter.Get(); }
		inline ID3D12Device* GetDevice() { return m_device.Get(); }
		inline ID3D12CommandQueue* GetDirectQueue() { return m_directQueue.Get(); }
	};
}