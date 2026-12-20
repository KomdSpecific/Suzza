#pragma once

#include "RhiTypes.h"

#include <d3d12.h>
#include <dxgi1_6.h>

namespace suz
{
	struct D3D12BackendContext
	{
		IDXGIFactory6* factory = nullptr;
		IDXGIAdapter1* adapter = nullptr;
		ID3D12Device4* device = nullptr;
		ID3D12CommandQueue* directQueue = nullptr;

		IDXGISwapChain3* swapChain = nullptr;
	};
}