#pragma once

#include "RhiTypes.h"
#include "vulkaninitialize/DeviceContext.h"

#include <vulkan/vulkan.h>

namespace suz
{
	/* ---- 被创建出来的离屏资源（每个 in-flight 飞行中的帧各一套） ---- */
	class VulkanRenderTarget
	{
		/* 该类禁止拷贝、移动(单例模式) */
		VulkanRenderTarget(VulkanRenderTarget&&) = delete;
		VulkanRenderTarget(const VulkanRenderTarget&) = delete;
		VulkanRenderTarget& operator=(VulkanRenderTarget&&) = delete;
		VulkanRenderTarget& operator=(const VulkanRenderTarget&) = delete;
	public:
		VulkanRenderTarget() = default;
		~VulkanRenderTarget();

		bool Init(
			const DeviceContext& Context,
			const RenderTargetDesc& Desc,
			VkRenderPass RenderPass,
			VkCommandPool CommandPool = VK_NULL_HANDLE				// [[maybe_unused]]
		);

		bool Recreate(const RenderTargetDesc& Desc);
		bool Resize(const RhiExtent2D& Extent);

		void Destroy();

		static constexpr VkFormat ConvertRhiToVulkanFormat(ERhiFormat RhiFormat);
		static constexpr ERhiFormat ConvertVulkanToRhiFormat(VkFormat VulkanFormat);

	private:
		bool CreateRenderTarget(const RenderTargetDesc& Desc);

		DeviceContext m_deviceContext = {};
		RenderTargetDesc m_renderDesc = {};
		/* 外部资源句柄 */
		VkRenderPass m_renderPass = VK_NULL_HANDLE;


		VkDescriptorSet m_uiDescriptorSet = VK_NULL_HANDLE;

		VkFramebuffer m_frameBuffer = VK_NULL_HANDLE;

		VkImage m_colorImage = VK_NULL_HANDLE;
		VkDeviceMemory m_colorMemory = VK_NULL_HANDLE;
		VkImageView m_colorImageView = VK_NULL_HANDLE;

		VkImage m_depthImage = VK_NULL_HANDLE;
		VkDeviceMemory m_depthMemory = VK_NULL_HANDLE;
		VkImageView m_depthImageView = VK_NULL_HANDLE;


		/* -------------------- 抽象层枚举映射 -------------------- */
		struct RhiFormatMapEntry
		{
			ERhiFormat rhiFormat;
			VkFormat vkFormat;
		};

		static constexpr Array<RhiFormatMapEntry, static_cast<usize>(ERhiFormat::COUNT)> m_formatMapping =
		{ {
			{ERhiFormat::RHI_UNDEFINED, VK_FORMAT_UNDEFINED},
			{ERhiFormat::RHI_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM},
			{ERhiFormat::RHI_R8G8B8A8_SNORM, VK_FORMAT_R8G8B8A8_SNORM},
			{ERhiFormat::RHI_R8G8B8A8_USCALED, VK_FORMAT_R8G8B8A8_USCALED},
			{ERhiFormat::RHI_R8G8B8A8_SSCALED, VK_FORMAT_R8G8B8A8_SSCALED},
			{ERhiFormat::RHI_R8G8B8A8_UINT, VK_FORMAT_R8G8B8A8_UINT},
			{ERhiFormat::RHI_R8G8B8A8_SINT, VK_FORMAT_R8G8B8A8_SINT},
			{ERhiFormat::RHI_R8G8B8A8_SRGB, VK_FORMAT_R8G8B8A8_SRGB},

			{ERhiFormat::RHI_B8G8R8A8_UNORM, VK_FORMAT_B8G8R8A8_UNORM},
			{ERhiFormat::RHI_B8G8R8A8_SNORM, VK_FORMAT_B8G8R8A8_SNORM},
			{ERhiFormat::RHI_B8G8R8A8_USCALED, VK_FORMAT_B8G8R8A8_USCALED},
			{ERhiFormat::RHI_B8G8R8A8_SSCALED, VK_FORMAT_B8G8R8A8_SSCALED},
			{ERhiFormat::RHI_B8G8R8A8_UINT, VK_FORMAT_B8G8R8A8_UINT},
			{ERhiFormat::RHI_B8G8R8A8_SINT, VK_FORMAT_B8G8R8A8_SINT},
			{ERhiFormat::RHI_B8G8R8A8_SRGB, VK_FORMAT_B8G8R8A8_SRGB},

			{ERhiFormat::RHI_R16G16B16A16_UNORM, VK_FORMAT_R16G16B16A16_UNORM},
			{ERhiFormat::RHI_R16G16B16A16_SNORM, VK_FORMAT_R16G16B16A16_SNORM},
			{ERhiFormat::RHI_R16G16B16A16_USCALED, VK_FORMAT_R16G16B16A16_USCALED},
			{ERhiFormat::RHI_R16G16B16A16_SSCALED, VK_FORMAT_R16G16B16A16_SSCALED},
			{ERhiFormat::RHI_R16G16B16A16_UINT, VK_FORMAT_R16G16B16A16_UINT},
			{ERhiFormat::RHI_R16G16B16A16_SINT, VK_FORMAT_R16G16B16A16_SINT},
			{ERhiFormat::RHI_R16G16B16A16_SFLOAT, VK_FORMAT_R16G16B16A16_SFLOAT},

			{ERhiFormat::RHI_D32_SFLOAT, VK_FORMAT_D32_SFLOAT},
			{ERhiFormat::RHI_S8_UINT, VK_FORMAT_S8_UINT},
			{ERhiFormat::RHI_D16_UNORM, VK_FORMAT_D16_UNORM},
			{ERhiFormat::RHI_D16_UNORM_S8_UINT, VK_FORMAT_D16_UNORM_S8_UINT},
			{ERhiFormat::RHI_D24_UNORM_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT},
			{ERhiFormat::RHI_D32_SFLOAT_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT},
		} };

	public:
		RenderTargetInfo GetRenderTargetInfo() const;
		RhiExtent2D GetRenderTargetExtent() const;

		inline const DeviceContext& GetDeviceContext() const { return m_deviceContext; }

		inline void SetUIDescriptorSet(const VkDescriptorSet& UIDescriptor) { m_uiDescriptorSet = UIDescriptor; }
		inline const VkDescriptorSet& GetUIDescriptorSet() const { return m_uiDescriptorSet; }

		inline const VkFramebuffer& GetFrameBuffer() const { return m_frameBuffer; }

		inline const VkImage& GetColorImage() const { return m_colorImage; }
		inline const VkDeviceMemory& GetColorMemory() const { return m_colorMemory; }
		inline const VkImageView& GetColorImageView() const { return m_colorImageView; }

		inline const VkImage& GetDepthImage() const { return m_depthImage; }
		inline const VkDeviceMemory& GetDepthMemory() const { return m_depthMemory; }
		inline const VkImageView& GetDepthImageView() const { return m_depthImageView; }
	};


	inline constexpr VkFormat VulkanRenderTarget::ConvertRhiToVulkanFormat(ERhiFormat RhiFormat)
	{
		for (const RhiFormatMapEntry& entry : m_formatMapping)
		{
			if (entry.rhiFormat == RhiFormat)
				return entry.vkFormat;
		}

		return VK_FORMAT_UNDEFINED;
	}

	inline constexpr ERhiFormat VulkanRenderTarget::ConvertVulkanToRhiFormat(VkFormat VulkanFormat)
	{
		for (const RhiFormatMapEntry& entry : m_formatMapping)
		{
			if (entry.vkFormat == VulkanFormat)
				return entry.rhiFormat;
		}

		return ERhiFormat::RHI_UNDEFINED;
	}
}