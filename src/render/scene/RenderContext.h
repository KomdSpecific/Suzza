#pragma once

namespace suz
{
	class IRenderDevice;
	class MeshResourceManager;
	class MaterialResourceManager;
	class BindlessSlotsAllocator;
	class ImageLoaderManager;
	class ModelLoaderManager;

	struct RenderContext
	{
		IRenderDevice* renderDevice = nullptr;

		MeshResourceManager* meshResourceManager = nullptr;
		MaterialResourceManager* materialResourceManager = nullptr;
		BindlessSlotsAllocator* bindlessSlotsAllocator = nullptr;

		ImageLoaderManager* imageLoaderManager = nullptr;
		ModelLoaderManager* modelLoaderManager = nullptr;
	};
}