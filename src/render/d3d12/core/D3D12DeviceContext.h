#pragma once

#include "macros/BuildMacro.h"
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#ifdef SUZZA_DEBUG
#define CHECK_BOOL(Func, ...) \
	if (!(Func)) \
	{ \
		SUZZA_LOG_ERROR(__VA_ARGS__); \
		return false; \
	}
#define CHECK_NULLPTR(Func, ...) \
	if (!(Func)) \
	{ \
		SUZZA_LOG_ERROR(__VA_ARGS__); \
		return nullptr; \
	}
#else
#define CHECK_BOOL(Func, ...) \
	if (!(Func)) \
	{ \
		return false; \
	}
#define CHECK_NULLPTR(Func, ...) \
	if (!(Func)) \
	{ \
		return nullptr; \
	}
#endif

namespace suz
{
	template<typename T>
	using ComRef = Microsoft::WRL::ComPtr<T>;

	struct D3D12DeviceContext
	{
		IDXGIFactory6* factory = nullptr;
		IDXGIAdapter1* adapter = nullptr;
		ID3D12Device* device = nullptr;
		ID3D12CommandQueue* directQueue = nullptr;

		const bool FactoryValid() const
		{
			return factory;
		}

		const bool AdapterValid() const
		{
			return adapter;
		}

		const bool DeviceValid() const
		{
			return device;
		}

		const bool DirectQueueValid() const
		{
			return directQueue;
		}
	};
}