#pragma once

#include "DeviceContext.h"
#include "VulkanResourceBase.h"

namespace suz
{
	/* 存储所有的管线配置信息 */
	struct PipelineConfigInfo
	{
		VkPipelineViewportStateCreateInfo viewportInfo = {};
		VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo = {};
		VkPipelineRasterizationStateCreateInfo rasterizationInfo = {};
		VkPipelineMultisampleStateCreateInfo multisampleInfo = {};
		VkPipelineColorBlendAttachmentState colorBlendAttachment = {};
		VkPipelineColorBlendStateCreateInfo colorBlendInfo = {};
		VkPipelineDepthStencilStateCreateInfo depthStencilInfo = {};
		VkPipelineDynamicStateCreateInfo dynamicStateInfo = {};
		VkPipelineVertexInputStateCreateInfo vertexInputState{};
		uint32 subpass = 0;
	};

	struct PipelineLayoutSpec
	{
		PipelineLayoutSpec(const DeviceContext& Context)
			: deviceContext(Context) {
		}

		DeviceContext deviceContext = {};

		Vector<VkDescriptorSetLayout> descriptorSetLayout{};
		Vector<VkPushConstantRange> constantRage{};

		static VkPipelineLayoutCreateInfo DefaultPipelineLayoutCreateInfo(const PipelineLayoutSpec& Spec);
	};

	class PipelineLayout : public VulkanResourceBase
	{
	public:
		PipelineLayout() = default;
		~PipelineLayout();

		bool Create(PipelineLayoutSpec& Spec);
		bool CreatePipelineLayout(PipelineLayoutSpec& Spec);

		void Destroy();

	private:
		/* 必要资源句柄 */
		DeviceContext m_deviceContext = {};

		VkPipelineLayout m_pipelineLayout = {};

	public:
		inline const VkPipelineLayout& GetPipelineLayout() const { return m_pipelineLayout; }
	};

	struct PipelineSpec
	{
		PipelineSpec(
			const DeviceContext& Context,
			const VkRenderPass& RenderPass,
			const VkPipelineLayout& Layout)
			: deviceContext(Context), renderPass(RenderPass), layout(Layout) {
		}

		DeviceContext deviceContext = {};
		VkRenderPass renderPass = {};
		VkPipelineLayout layout = {};

		/* 管线着色器信息 */
		Vector<VkPipelineShaderStageCreateInfo> shaderStages{};

		VkShaderModule vertShaderMoudle{};
		VkShaderModule fragShaderMoudle{};

		/* 顶点绑定和顶点属性描述信息 */
		Vector<VkVertexInputBindingDescription> bindingDescriptions{};
		Vector<VkVertexInputAttributeDescription> attributeDescriptions{};

		PipelineConfigInfo pipelineConfigInfo{};

		static PipelineConfigInfo DefaultPipelineConfigInfo();
		static VkPipelineVertexInputStateCreateInfo DefaultVertexInputStateCreateInfo(const PipelineSpec& Spec);
		static VkGraphicsPipelineCreateInfo DefaultGraphicsPipelineCreateInfo(const PipelineSpec& Spec);
	};

	class Pipeline : public VulkanResourceBase
	{
	public:
		Pipeline() = default;
		~Pipeline();

		bool Create(PipelineSpec& Spec);
		bool CreateGraphicsPipeline(PipelineSpec& Spec);

		void Destroy();

		static void CreateShaderMoudle(const VkDevice& Device, const std::vector<char>& ShaderCode, VkShaderModule* ShaderMoudle);

	private:
		/* 必要资源句柄 */
		DeviceContext m_deviceContext = {};

		VkPipeline m_graphicsPipeline = {};

	public:
		inline const VkPipeline& GetGraphicsPipeline() const { return m_graphicsPipeline; }
	};
}
