#include "D3D12Device.h"
#include "macros/BuildMacro.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	D3D12Device::~D3D12Device()
	{
	}

	bool D3D12Device::Init()
	{
#ifdef SUZZA_DEBUG
		CHECK_BOOL(InitDebugInterface());
#endif
		CHECK_BOOL(CreateD3D12Factory());
		CHECK_BOOL(SelectD3D12Adapter());
		CHECK_BOOL(CreateDevice());
#ifdef SUZZA_DEBUG
		CHECK_BOOL(RegisterD3D12DebugMessageCallback());
		EnableDXGIDebug();
#endif
		CHECK_BOOL(CreateDirectQueue());

		return true;
	}

	void D3D12Device::Destroy()
	{
		m_directQueue.Reset();
#ifdef SUZZA_DEBUG
		m_dxgiInfoQueue.Reset();
		UnRegisterD3D12DebugMessageCallback();
		m_debugInfoQueue.Reset();
#endif
		m_device.Reset();
		m_adapter.Reset();
		m_factory.Reset();
		m_d3d12Debug.Reset();
		m_dxgiDebug.Reset();
	}

	void D3D12Device::DumpDXGIMessages()
	{
#ifdef SUZZA_DEBUG
		if (!m_dxgiInfoQueue) return;

		std::lock_guard<std::mutex> lock(m_d3dDebugLogMtx);

		UINT64 count = m_dxgiInfoQueue->GetNumStoredMessagesAllowedByRetrievalFilters(DXGI_DEBUG_ALL);
		for (UINT64 i = 0; i < count; i++)
		{
			SIZE_T length = 0;
			if (FAILED(m_dxgiInfoQueue->GetMessageA(DXGI_DEBUG_ALL, i, nullptr, &length)) || length == 0)
				continue;

			Vector<char> buffer(length);
			DXGI_INFO_QUEUE_MESSAGE* message = reinterpret_cast<DXGI_INFO_QUEUE_MESSAGE*>(buffer.data());
			if (SUCCEEDED(m_dxgiInfoQueue->GetMessageA(DXGI_DEBUG_ALL, i, message, &length)))
			{
				char charBuffer[1024];
				snprintf(charBuffer, sizeof(charBuffer),
					"[DXGI %s %s] ID:%d | %s",
					DXGICategoryToString(message->Category),
					DXGISeverityToString(message->Severity),
					static_cast<int>(message->ID),
					message->pDescription
				);
			}
		}

		m_dxgiInfoQueue->ClearStoredMessages(DXGI_DEBUG_ALL);
#endif // SUZZA_DEBUG
	}

	const char* D3D12Device::DXGISeverityToString(DXGI_INFO_QUEUE_MESSAGE_SEVERITY Severity)
	{
		switch (Severity)
		{
		case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION:	return "CORRUPTION";

		case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR:		return "ERROR";

		case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_WARNING:		return "WARNING";

		case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_INFO:			return "INFO";

		case DXGI_INFO_QUEUE_MESSAGE_SEVERITY_MESSAGE:		return "MESSAGE";

		default:											return "UNKNOWN";
		}
	}

	const char* D3D12Device::DXGICategoryToString(DXGI_INFO_QUEUE_MESSAGE_CATEGORY Category)
	{
		switch (Category)
		{
		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_UNKNOWN:			return "UNKNOWN";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_MISCELLANEOUS:	return "MISCELLANEOUS";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_INITIALIZATION:	return "INITIALIZATION";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_CLEANUP:			return "CLEANUP";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_COMPILATION:		return "COMPILATION";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_STATE_CREATION:	return "STATE_CREATE";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_STATE_SETTING:	return "STATE_SET";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_STATE_GETTING:	return "STATE_GET";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_RESOURCE_MANIPULATION:	return "RESOURCE";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_EXECUTION:		return "EXECUTION";

		case DXGI_INFO_QUEUE_MESSAGE_CATEGORY_SHADER:			return "SHADER";

		default:												return "UNKNOWN";
		}
	}

	bool D3D12Device::InitDebugInterface()
	{
#ifdef SUZZA_DEBUG
		/* 打开 D3D12 调试层 */
		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&m_d3d12Debug))))
		{
			m_d3d12Debug->EnableDebugLayer();
		}

		/* 打开 DXGI 调试层 */
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&m_dxgiDebug))))
		{
			m_dxgiDebug->EnableLeakTrackingForThread();
		}

		return true;
#else
		return true;
#endif
	}

	bool D3D12Device::CreateD3D12Factory()
	{
		uint32 flags = 0;
#ifdef SUZZA_DEBUG
		flags |= DXGI_CREATE_FACTORY_DEBUG;

#endif
		HRESULT result = CreateDXGIFactory2(flags, IID_PPV_ARGS(&m_factory));
		if (result < 0 && flags != 0)
		{
			SUZZA_LOG_ERROR("DXGI 调试工厂不可用, 回退到普通工厂!");
			result = CreateDXGIFactory2(0, IID_PPV_ARGS(&m_factory));
		}

		if (result < 0)
		{
			SUZZA_LOG_ERROR("DXGIFactory2 创建失败!");
			return false;
		}

		return true;
	}

	bool D3D12Device::SelectD3D12Adapter()
	{
		IDXGIAdapter1* adapter = nullptr;
		for (usize adapterIndex = 0; ; adapterIndex++)
		{
			HRESULT result = m_factory->EnumAdapterByGpuPreference(adapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));

			if (result == DXGI_ERROR_NOT_FOUND)
				break;

			if (result < 0)
				break;

			DXGI_ADAPTER_DESC1 desc{};
			adapter->GetDesc1(&desc);

			/* 跳过软渲染WARP */
			if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
			{
				adapter->Release();
				continue;
			}

			/* 检测适配器是否支持 D3D12 */
			if (SUCCEEDED(D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), nullptr)))
			{
				m_adapter = ComRef<IDXGIAdapter1>(adapter);
				return true;
			}

			adapter->Release();
		}

		SUZZA_LOG_ERROR("无法找到合适的枚举适配器!");
		return false;
	}

	bool D3D12Device::CreateDevice()
	{
		if (FAILED(D3D12CreateDevice(m_adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device))))
		{
			SUZZA_LOG_ERROR("D3D12: 创建逻辑设备失败!");
			return false;
		}

		return true;
	}

	bool D3D12Device::CreateDirectQueue()
	{
		D3D12_COMMAND_QUEUE_DESC desc{};
		desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
		desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
		desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

		if (FAILED(m_device->CreateCommandQueue(&desc, IID_PPV_ARGS(&m_directQueue))))
		{
			SUZZA_LOG_ERROR("创建命令队列失败!");
			return false;
		}

		return true;
	}

	bool D3D12Device::RegisterD3D12DebugMessageCallback()
	{
		if (!m_device) return false;

		if (FAILED(m_device->QueryInterface(IID_PPV_ARGS(&m_debugInfoQueue))))
		{
			return false;
		}

		/* 注册验证层回调 */
		m_debugInfoQueue->RegisterMessageCallback(
			DebugMessageCallback,
			D3D12_MESSAGE_CALLBACK_FLAG_NONE,
			nullptr,
			&m_d3d12CallbackCookie
		);

		return true;
	}

	void D3D12Device::UnRegisterD3D12DebugMessageCallback()
	{
		if (!m_device || m_d3d12CallbackCookie == 0) return;

		if (SUCCEEDED(m_device->QueryInterface(IID_PPV_ARGS(&m_debugInfoQueue))))
		{
			m_debugInfoQueue->UnregisterMessageCallback(m_d3d12CallbackCookie);
			m_d3d12CallbackCookie = 0;
		}
	}

	void D3D12Device::EnableDXGIDebug()
	{
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&m_dxgiInfoQueue))))
		{
			m_dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, TRUE);
			m_dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		}
	}

	void CALLBACK D3D12Device::DebugMessageCallback(
		D3D12_MESSAGE_CATEGORY Category,
		D3D12_MESSAGE_SEVERITY Severity,
		D3D12_MESSAGE_ID ID,
		LPCSTR pDescription,
		void* pContext
	)
	{
		std::lock_guard<std::mutex> lock(m_d3dDebugLogMtx);

		/* 过滤不需要的验证层消息 */
		if (Severity > D3D12_MESSAGE_SEVERITY_WARNING) return;

		char buffer[1024];
		snprintf(buffer, sizeof(buffer),
			"[d3d12 %s %s] id: %d | %s",
			D3D12CategoryToString(Category),
			D3D12SeverityToString(Severity),
			static_cast<int>(ID),
			pDescription
		);

		printf("%s\n\n", buffer);
	}

	const char* D3D12Device::D3D12SeverityToString(D3D12_MESSAGE_SEVERITY Severity)
	{
		switch (Severity)
		{
		case D3D12_MESSAGE_SEVERITY_CORRUPTION:		return "CORRUPTION";

		case D3D12_MESSAGE_SEVERITY_ERROR:			return "ERROR";

		case D3D12_MESSAGE_SEVERITY_WARNING:		return "WARNING";

		case D3D12_MESSAGE_SEVERITY_INFO:			return "INFO";

		case D3D12_MESSAGE_SEVERITY_MESSAGE:		return "MESSAGE";

		default:									return "UNKNOWN";
		}
	}

	const char* D3D12Device::D3D12CategoryToString(D3D12_MESSAGE_CATEGORY Category)
	{
		switch (Category)
		{
		case D3D12_MESSAGE_CATEGORY_APPLICATION_DEFINED:	return "APPLICATION_DEFINED";

		case D3D12_MESSAGE_CATEGORY_MISCELLANEOUS:			return "MISCELLANEOUS";

		case D3D12_MESSAGE_CATEGORY_INITIALIZATION:			return "INITIALIZATION";

		case D3D12_MESSAGE_CATEGORY_CLEANUP:				return "CLEANUP";

		case D3D12_MESSAGE_CATEGORY_COMPILATION:			return "COMPILATION";

		case D3D12_MESSAGE_CATEGORY_STATE_CREATION:			return "STATE_CREATE";

		case D3D12_MESSAGE_CATEGORY_STATE_SETTING:			return "STATE_SET";

		case D3D12_MESSAGE_CATEGORY_STATE_GETTING:			return "STATE_GET";

		case D3D12_MESSAGE_CATEGORY_RESOURCE_MANIPULATION:	return "RESOURCE";

		case D3D12_MESSAGE_CATEGORY_EXECUTION:				return "EXECUTION";

		case D3D12_MESSAGE_CATEGORY_SHADER:					return "SHADER";

		default:											return "UNKNOWN";
		}
	}
}