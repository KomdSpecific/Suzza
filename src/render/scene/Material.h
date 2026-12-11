#pragma once

#include "SuzzaTypes.h"
#include "macros/DrawingConfigMacro.h"
#include "Texture.h"

#include <string>
#include <utility>

namespace suz
{
	struct RenderContext;

	class IRenderDevice;

	class Material
	{
	public:
		explicit Material(RenderContext* Context, IRenderDevice* RenderDevice, const std::string& FilePath = "");
		~Material();

		void Destroy();

		void SetMaterialSlot(const uint16& SlotIndex);
		const uint16& GetMaterialSlot() const;

	private:
		uint16 m_materialSlot = MAX_SAMPLED_TEXTURE_IMAGES_SLOTS;

		std::unique_ptr<Texture> m_texture = {};
	};
}