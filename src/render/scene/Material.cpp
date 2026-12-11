#include "Material.h"
#include "RenderContext.h"
#include "RenderDevice.h"
#include "VulkanResourceManager.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	Material::Material(RenderContext* Context, IRenderDevice* RenderDevice, const std::string& FilePath)
	{
		m_texture = std::make_unique<Texture>(Context, RenderDevice);

		m_texture->InitTexture(FilePath);
	}

	Material::~Material()
	{
	}

	void Material::Destroy()
	{
		m_texture->Destroy();
	}

	void Material::SetMaterialSlot(const uint16& SlotIndex)
	{
		m_materialSlot = SlotIndex;
		/* 通知纹理使用插槽更改 */
		m_texture->UpdateTextureSlot(SlotIndex);
	}

	const uint16& Material::GetMaterialSlot() const
	{
		return m_materialSlot;
	}
}