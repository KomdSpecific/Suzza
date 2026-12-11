#pragma once

#include "SuzzaTypes.h"
#include "RhiResource.h"

namespace suz
{
	struct RenderContext;

	class IRenderDevice;

	class Texture
	{
	public:
		Texture(RenderContext* Context, IRenderDevice* RenderDevice);
		~Texture();

		void InitTexture(const std::string FilePath = "");

		void Destroy();

		void UpdateTextureSlot(uint16 SlotIndex);

	private:
		//void CreateTextureImage(const std::string FilePath);		// 创建纹理图像
		//void CreateTextureImageView();								// 创建纹理图像视图

		//VkPhysicalDevice m_physcialDevice;
		//VkDevice m_device;
		RenderContext* m_renderContext = nullptr;
		IRenderDevice* m_renderDevice = nullptr;

		RhiTextureHandle m_textureHandle = {};
		bool m_isAlive = true;

		/*VkImage m_textureImage = {};
		VkDeviceMemory m_textureMemory = {};
		VkImageView m_textureImageView = {};

		bool m_isAlive = true;

	public:
		inline const VkImage& GetTextureImage() const { return m_textureImage; }
		inline const VkDeviceMemory& GetTextureMemory() const { return m_textureMemory; }
		inline const VkImageView& GetTextureImageView() const { return m_textureImageView; }*/
	};
}