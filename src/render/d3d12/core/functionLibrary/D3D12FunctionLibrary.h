#pragma once

#include "SuzzaTypes.h"
#include "D3D12DeviceContext.h"

namespace suz
{
	class D3D12FunctionLibrary
	{
	public:
		static void TransitionResource(ID3D12Resource* TargetResource, ID3D12GraphicsCommandList* CommandList, D3D12_RESOURCE_STATES BeforeState, D3D12_RESOURCE_STATES AfterState);

		static void CreateResource(ID3D12Device* Device, uint64 Size, D3D12_HEAP_TYPE HeapType, D3D12_RESOURCE_STATES State, ID3D12Resource** OutResource);
		static void CreateResource(ID3D12Device* Device, uint32 Width, uint32 Height, D3D12_RESOURCE_DIMENSION Dimension, DXGI_FORMAT Format, D3D12_TEXTURE_LAYOUT Layout, D3D12_RESOURCE_FLAGS Flags, D3D12_HEAP_TYPE HeapType, D3D12_RESOURCE_STATES State, D3D12_CLEAR_VALUE* PClearValue, ID3D12Resource** OutResource);

		static void CopyBufferToTexture(ID3D12GraphicsCommandList* CommandList, ID3D12Resource* SrcResource, ID3D12Resource* DstResource, D3D12_RESOURCE_STATES DstInitialState, DXGI_FORMAT Format, uint32 Width, uint32 Height, uint32 RowPitch);

		static D3D12_RESOURCE_DESC CreateDefaultTextureDesc(uint32 Width, uint32 Height, DXGI_FORMAT Format, D3D12_RESOURCE_FLAGS Flags);
	};
}