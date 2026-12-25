#include "functionLibrary/D3D12FunctionLibrary.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	void D3D12FunctionLibrary::TransitionResource(ID3D12Resource* TargetResource, ID3D12GraphicsCommandList* CommandList, D3D12_RESOURCE_STATES BeforeState, D3D12_RESOURCE_STATES AfterState)
	{
		D3D12_RESOURCE_BARRIER barrier{};
		barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
		barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;

		barrier.Transition.pResource = TargetResource;
		barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		barrier.Transition.StateBefore = BeforeState;
		barrier.Transition.StateAfter = AfterState;
		CommandList->ResourceBarrier(1, &barrier);
	}

	void D3D12FunctionLibrary::CreateResource(ID3D12Device* Device, uint64 Size, D3D12_HEAP_TYPE HeapType, D3D12_RESOURCE_STATES State, ID3D12Resource** OutResource)
	{
		if (!Device || !OutResource)
			return;

		D3D12_RESOURCE_DESC desc{};
		desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		desc.Width = static_cast<UINT64>(Size);
		desc.Height = 1;
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.Format = DXGI_FORMAT_UNKNOWN;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		desc.Flags = D3D12_RESOURCE_FLAG_NONE;

		D3D12_HEAP_PROPERTIES heapProp{};
		heapProp.Type = HeapType;
		heapProp.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		heapProp.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
		heapProp.CreationNodeMask = 1;
		heapProp.VisibleNodeMask = 1;

		ID3D12Resource* resource = nullptr;
		if (FAILED(Device->CreateCommittedResource(
			&heapProp,
			D3D12_HEAP_FLAG_NONE,
			&desc,
			State,
			nullptr,
			IID_PPV_ARGS(&resource)
		)))
		{
			SUZZA_LOG_ERROR("创建缓冲资源失败!");
			*OutResource = nullptr;
			return;
		}

		*OutResource = resource;
	}

	void D3D12FunctionLibrary::CreateResource(ID3D12Device* Device, uint32 Width, uint32 Height, D3D12_RESOURCE_DIMENSION Dimension, DXGI_FORMAT Format, D3D12_TEXTURE_LAYOUT Layout, D3D12_RESOURCE_FLAGS Flags, D3D12_HEAP_TYPE HeapType, D3D12_RESOURCE_STATES State, D3D12_CLEAR_VALUE* PClearValue, ID3D12Resource** OutResource)
	{
		if (!Device || !OutResource)
			return;

		D3D12_RESOURCE_DESC desc{};
		desc.Dimension = Dimension;
		desc.Width = static_cast<UINT64>(Width);
		desc.Height = static_cast<UINT64>(Height);
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Format = Format;
		desc.Layout = Layout;
		desc.Flags = Flags;

		D3D12_HEAP_PROPERTIES heapProp{};
		heapProp.Type = HeapType;
		heapProp.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		heapProp.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
		heapProp.CreationNodeMask = 1;
		heapProp.VisibleNodeMask = 1;

		ID3D12Resource* resource = nullptr;
		if (FAILED(Device->CreateCommittedResource(
			&heapProp,
			D3D12_HEAP_FLAG_NONE,
			&desc,
			State,
			PClearValue,
			IID_PPV_ARGS(&resource)
		)))
		{
			SUZZA_LOG_ERROR("创建缓冲资源失败!");
			*OutResource = nullptr;
			return;
		}

		*OutResource = resource;
	}

	void D3D12FunctionLibrary::CopyBufferToTexture(ID3D12GraphicsCommandList* CommandList, ID3D12Resource* SrcResource, ID3D12Resource* DstResource, D3D12_RESOURCE_STATES DstInitialState, DXGI_FORMAT Format, uint32 Width, uint32 Height, uint32 RowPitch)
	{
		/* 设置拷贝源资源 */
		D3D12_TEXTURE_COPY_LOCATION source{};
		source.pResource = SrcResource;
		source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		source.PlacedFootprint.Offset = 0;
		source.PlacedFootprint.Footprint.Format = Format;
		source.PlacedFootprint.Footprint.Width = Width;
		source.PlacedFootprint.Footprint.Height = Height;
		source.PlacedFootprint.Footprint.Depth = 1;
		source.PlacedFootprint.Footprint.RowPitch = static_cast<UINT>(RowPitch);

		/* 设置拷贝目标资源 */
		D3D12_TEXTURE_COPY_LOCATION destination{};
		destination.pResource = DstResource;
		destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		destination.SubresourceIndex = 0;

		CommandList->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);

		/* 将目标资源转换成固定格式 */
		TransitionResource(
			DstResource,
			CommandList,
			DstInitialState,
			D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE
		);
	}

	D3D12_RESOURCE_DESC D3D12FunctionLibrary::CreateDefaultTextureDesc(uint32 Width, uint32 Height, DXGI_FORMAT Format, D3D12_RESOURCE_FLAGS Flags)
	{
		D3D12_RESOURCE_DESC desc{};
		desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		desc.Width = static_cast<UINT64>(Width);
		desc.Height = static_cast<UINT64>(Height);
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Format = Format;
		desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		desc.Flags = Flags;

		return desc;
	}
}