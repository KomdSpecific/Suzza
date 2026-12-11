#pragma once

#include "Mesh.h"
#include "Material.h"
#include "macros/DrawingConfigMacro.h"
#include "SuzzaTypes.h"
#include "ObjectManagerBase.h"

namespace suz
{
	struct RenderContext;

	class IRenderDevice;

	struct MeshHandle : public HandleBase
	{
		using HandleBase::HandleBase;
	};

	/* 负责全局管理Mesh */
	class MeshResourceManager : public PointerPoolBase<Mesh>
	{
	public:
		MeshResourceManager() = default;

		void Init(RenderContext& Context) { m_renderContext = &Context; }

		void Destroy();


		MeshHandle LoadMesh(const std::vector<Vertex>& Vertices, const std::vector<uint32>& Indices);
		MeshHandle LoadMesh(Mesh* MeshToLoad);

		void UnLoadMesh(MeshHandle Handle);

		Mesh* GetLoadedMesh(MeshHandle Handle);

	private:
		MeshResourceManager(const MeshResourceManager&) = delete;
		MeshResourceManager& operator=(const MeshResourceManager&) = delete;

		RenderContext* m_renderContext = nullptr;
		IRenderDevice* m_renderDevice = nullptr;
	};


	/* 负责全局管理Material */
	struct MaterialHandle : public HandleBase
	{
		using HandleBase::HandleBase;
	};

	class MaterialResourceManager : public PointerPoolBase<Material>
	{
	public:
		MaterialResourceManager() = default;

		void Init(RenderContext& Context) { m_renderContext = &Context; }

		void Destroy();


		MaterialHandle LoadMaterial(Material* MaterialToLoad);

		void UnLoadMaterial(const MaterialHandle& MaterialId);

		Material* GetLoadedMaterial(const MaterialHandle& MaterialId);

	private:
		MaterialResourceManager(const MaterialResourceManager&) = delete;
		MaterialResourceManager& operator=(const MaterialResourceManager&) = delete;

		RenderContext* m_renderContext = nullptr;
	};



	class BindlessSlotsAllocator
	{
		struct SlotInfo
		{
			uint16 slotIndex = 0;
			uint32 generation = 0;
		};

	public:
		BindlessSlotsAllocator() = default;

		void Destroy();

	private:
		BindlessSlotsAllocator(const BindlessSlotsAllocator&) = delete;
		BindlessSlotsAllocator& operator=(const BindlessSlotsAllocator&) = delete;

	public:
		uint16 AllocateBindlessSlots(const MaterialHandle& Handle);
		uint16 GetMaterialBindlessSlots(const MaterialHandle& Handle);

		void MarkedTargetSlotsRelease(const MaterialHandle& Handle);
		void MarkedTargetSlotsRelease(const uint16& SlotIndex);

		void ReleaseSlots();

	private:
		std::unordered_map<uint32, SlotInfo> m_textureSlots = {};
		std::array<bool, MAX_SAMPLED_TEXTURE_IMAGES_SLOTS> m_slotsStatus = { false };

		/* 等待释放纹理资源的插槽 */
		std::unordered_map<uint32, byte> m_waitReleaseSlots = {};

		uint16 m_slotsIndex = 0;
	};
}