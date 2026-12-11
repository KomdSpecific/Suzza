//#pragma once
//
//#include "DrawList.h"
//#include "SingleDelegateDeclareMacro.h"
//
//#include <vulkan/vulkan.h>
//
//DECLARE_SINGLE_DELEGATE_ONE_PARAM(RecordCommandBufferDelegate, VkCommandBuffer)
//
//namespace suz
//{
//	class IRenderDevice;
//
//	class PipelineLayout;
//	class Pipeline;
//
//	struct ViewportConfig;
//	struct RenderTargetInfo;
//
//	/*struct ViewportConfigInfo
//	{
//		VkViewport viewport;
//		VkRect2D scissor;
//	};*/
//
//	struct DrawStage
//	{
//		PipelineLayout* pipelineLayout = nullptr;
//		Pipeline* pipeline = nullptr;
//		DrawList* drawList = nullptr;
//
//		/* 网格这种"每条 pipeline 只有一个常量"的场合用它 */
//		const void* pipelinePushConstant = nullptr;
//		uint32 constantSize = 0;
//	};
//
//	class ScenePass
//	{
//	public:
//		ScenePass() = default;
//		~ScenePass();
//
//		void ExecuteDelegate(const VkCommandBuffer& CommandBuffer);
//
//		void BeginRecordCommandBuffer(const VkCommandBuffer& CommandBuffer);
//		void RecordPassCommandBuffer(
//			const VkCommandBuffer& CommandBuffer,
//			const RenderTargetInfo& RenderInfo,
//			const ViewportConfig& Viewport,
//			const Vector<VkDescriptorSet>& DescriptorSets,
//			const Vector<DrawStage>& Stages,
//			const Vector<VkClearValue>& ClearValues,
//			bool bDrawUI
//		);
//		void EndRecordCommandBuffer(const VkCommandBuffer& CommandBuffer);
//
//	private:
//		VkRenderPassBeginInfo CreateBeginRenderPass(const RenderTargetInfo& RenderConfig, const Vector<VkClearValue>& ClearValues);
//		//ViewportConfigInfo CreateViewportConfig(const ViewportConfig& Viewport);
//
//		IRenderDevice* m_renderDevice = nullptr;
//
//		/* 命令缓冲区记录单播委托 */
//		RecordCommandBufferDelegate m_commandBufferDelegate;
//
//	public:
//		inline RecordCommandBufferDelegate& GetRecordCommandBufferDelegate() { return m_commandBufferDelegate; }
//	};
//}