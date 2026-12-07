#include "Texture.h"
#include "RenderContext.h"
#include "VulkanResourceManager.h"
#include "functionLibrary/VulkanFunctionLibrary.h"
#include "ImageLoaderManager.h"
#include "file/FileSystem.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	Texture::Texture(RenderContext& Context)
		: m_physcialDevice(Context.vulkanResourceManager->GetDeviceContext().physicalDevice),
		m_device(Context.vulkanResourceManager->GetDeviceContext().device),
		m_renderContext(&Context)
	{
	}

	Texture::~Texture()
	{
		if (m_isAlive)
		{
			SUZZA_LOG_ERROR("Class Texture Warning: 未调用Destroy手动销毁!");
			Destroy();
		}
	}

	void Texture::InitTexture(const std::string FilePath)
	{
		CreateTextureImage(FilePath);
		CreateTextureImageView();
	}

	void Texture::Destroy()
	{
		if (!m_isAlive) return;

		vkDestroyImageView(m_device, m_textureImageView, nullptr);

		vkDestroyImage(m_device, m_textureImage, nullptr);
		vkFreeMemory(m_device, m_textureMemory, nullptr);

		m_isAlive = false;
	}

	void Texture::UpdateTextureSlot(uint16 SlotIndex)
	{
		VulkanResourceManager* vkManager = m_renderContext->vulkanResourceManager;
		vkManager->GetDescriptor()->UpdateBindlessDescriptor(m_textureImageView, vkManager->GetTextureSampler()->GetTextureSampler(), SlotIndex);
	}

	void Texture::CreateTextureImage(const std::string FilePath)
	{
		CommandContext* commandContext = m_renderContext->vulkanResourceManager->GetCommandContext();
		BufferContext* bufferContext = m_renderContext->vulkanResourceManager->GetBufferContext();

		ImageData image{};
		if (FilePath.empty())
		{
			std::filesystem::path filePath = FileSystem::GetAssetsFolder() / "textures" / "brick.jpg";
			image = m_renderContext->imageLoaderManager->LoadImage(filePath.string());
		}
		else
		{
			image = m_renderContext->imageLoaderManager->LoadImage(FilePath);
		}

		VkDeviceSize imageSize = image.texWidth * image.texHeight * 4;

		/* 创建暂存缓冲区, 用于临时存储 */
		VkBuffer stagingBuffer{};
		VkDeviceMemory stagingMemory{};

		bufferContext->CreateBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingMemory);

		/* 将显存拷贝到CPU可读取的内存中 */
		void* imageData;
		vkMapMemory(m_device, stagingMemory, 0, imageSize, 0, &imageData);
		memcpy(imageData, image.pixels, static_cast<size_t>(imageSize));
		vkUnmapMemory(m_device, stagingMemory);

		/* 清理原始像素数组 */
		m_renderContext->imageLoaderManager->UnLoadImage(image);

		VulkanFunctionLibrary::CreateImage(
			m_physcialDevice,
			m_device,
			image.texWidth, image.texHeight,
			VK_FORMAT_R8G8B8A8_SRGB,
			VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			m_textureImage, m_textureMemory
		);

		commandContext->TransitionImageLayout(m_textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
		/* 复制缓冲区到图像 */
		commandContext->CopyBufferToImage(stagingBuffer, m_textureImage, image.texWidth, image.texHeight);
		/* 转换图像格式以便于着色器访问 */
		commandContext->TransitionImageLayout(m_textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

		/* 销毁临时缓冲区 */
		vkDestroyBuffer(m_device, stagingBuffer, nullptr);
		vkFreeMemory(m_device, stagingMemory, nullptr);
	}

	void Texture::CreateTextureImageView()
	{
		m_textureImageView = VulkanFunctionLibrary::CreateImageView(m_device, m_textureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT);
	}
}