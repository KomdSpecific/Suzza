#pragma once

namespace suz
{
	class IRenderDevice;
	class VulkanResourceManager;
	class MeshResourceManager;
	class MaterialResourceManager;
	class BindlessSlotsAllocator;
	class ImageLoaderManager;
	class ModelLoaderManager;

	struct RenderContext
	{
		IRenderDevice* renderDevice = nullptr;
		VulkanResourceManager* vulkanResourceManager = nullptr;

		MeshResourceManager* meshResourceManager = nullptr;
		MaterialResourceManager* materialResourceManager = nullptr;
		BindlessSlotsAllocator* bindlessSlotsAllocator = nullptr;

		ImageLoaderManager* imageLoaderManager = nullptr;
		ModelLoaderManager* modelLoaderManager = nullptr;
	};
}