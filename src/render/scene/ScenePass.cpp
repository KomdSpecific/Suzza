//#include "ScenePass.h"
//#include "RenderDevice.h"
//#include "Mesh.h"
//#include "RhiTypes.h"
//#include "Pipeline.h"
//
//#include "debug/SuzzaLog.h"
//
//namespace suz
//{
//	ScenePass::~ScenePass()
//	{
//	}
//
//	void ScenePass::ExecuteDelegate(const VkCommandBuffer& CommandBuffer)
//	{
//		/* 广播执行命令缓冲区委托 */
//		m_commandBufferDelegate.Execute(CommandBuffer);
//	}
//
//	void ScenePass::BeginRecordCommandBuffer(const VkCommandBuffer& CommandBuffer)
//	{
//		VkCommandBufferBeginInfo commandBegin{};
//		commandBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
//		commandBegin.flags = 0;
//		commandBegin.pInheritanceInfo = nullptr;
//
//		if (vkBeginCommandBuffer(CommandBuffer, &commandBegin) != VK_SUCCESS)
//		{
//			SUZZA_LOG_ERROR("开始记录命令缓冲区失败!");
//		}
//	}
//
//	void ScenePass::RecordPassCommandBuffer(
//		const VkCommandBuffer& CommandBuffer,
//		const RenderTargetInfo& RenderInfo,
//		const ViewportConfig& Viewport,
//		const Vector<VkDescriptorSet>& DescriptorSets,
//		const Vector<DrawStage>& Stages,
//		const Vector<VkClearValue>& ClearValues,
//		bool bDrawUI
//	)
//	{
//		/* 配置渲染通道信息 */
//		VkRenderPassBeginInfo renderPassBegin = CreateBeginRenderPass(RenderInfo, ClearValues);
//		/* 将命令缓冲区和渲染通道绑定 */
//		vkCmdBeginRenderPass(CommandBuffer, &renderPassBegin, VK_SUBPASS_CONTENTS_INLINE);
//
//		//ViewportConfigInfo viewportConfig = CreateViewportConfig(Viewport);
//		/* 设置图形视口和裁剪矩形区域 */
//		//vkCmdSetViewport(CommandBuffer, 0, 1, &viewportConfig.viewport);
//		//vkCmdSetScissor(CommandBuffer, 0, 1, &viewportConfig.scissor);
//
//		for (const DrawStage& stage : Stages)
//		{
//			if (!stage.pipeline)
//				continue;
//
//			/* 绑定图形管线 */
//			vkCmdBindPipeline(CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, stage.pipeline->GetGraphicsPipeline());
//
//			/* 绑定描述符集合, 并从映射内存读取数据 */
//			/* 绑定摄像机描述符和Bindless描述符 */
//			vkCmdBindDescriptorSets(CommandBuffer,
//				VK_PIPELINE_BIND_POINT_GRAPHICS, stage.pipelineLayout->GetPipelineLayout(),
//				0, static_cast<uint32>(DescriptorSets.size()), DescriptorSets.data(),
//				0, nullptr
//			);
//
//			if (stage.pipelinePushConstant)
//			{
//				vkCmdPushConstants(CommandBuffer, stage.pipelineLayout->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, stage.constantSize, stage.pipelinePushConstant);
//			}
//
//			if (!stage.drawList || stage.drawList->IsEmpty())
//			{
//				vkCmdDraw(CommandBuffer, 3, 1, 0, 0);
//				continue;
//			}
//
//			for (const auto& [mesh, modelConstants] : stage.drawList->GetDrawQueue())
//			{
//				/* 绑定顶点缓冲 */
//				VkDeviceSize offset = 0;												// 定义读取顶点数据的字节偏移量
//				vkCmdBindVertexBuffers(CommandBuffer, 0, 1, &mesh->GetMeshVertexBuffer(), &offset);
//				vkCmdBindIndexBuffer(CommandBuffer, mesh->GetMeshIndexBuffer(), 0, VK_INDEX_TYPE_UINT32);
//
//				for (const ModelConstant& constant : modelConstants)
//				{
//					vkCmdPushConstants(CommandBuffer, stage.pipelineLayout->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(ModelConstant), &constant);
//
//					/* 发出绘制命令 */
//					/* 告诉Vulkan使用索引缓冲区 */
//					vkCmdDrawIndexed(CommandBuffer, mesh->GetIndexBufferSize(), 1, 0, 0, 0);
//				}
//			}
//		}
//
//		/* 广播执行命令缓冲区委托 */
//		if (bDrawUI)
//		{
//			m_commandBufferDelegate.Execute(CommandBuffer);
//		}
//
//		/* 结束渲染通道 */
//		vkCmdEndRenderPass(CommandBuffer);
//	}
//
//	void ScenePass::EndRecordCommandBuffer(const VkCommandBuffer& CommandBuffer)
//	{
//		/* 结束记录命令缓冲区 */
//		if (vkEndCommandBuffer(CommandBuffer) != VK_SUCCESS)
//		{
//			SUZZA_LOG_ERROR("结束记录命令缓冲区失败!");
//		}
//	}
//
//	VkRenderPassBeginInfo ScenePass::CreateBeginRenderPass(const RenderTargetInfo& RenderConfig, const Vector<VkClearValue>& ClearValues)
//	{
//		/* 配置渲染通道信息 */
//		VkRenderPassBeginInfo renderPassInfo{};
//		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
//		renderPassInfo.renderPass = static_cast<VkRenderPass>(RenderConfig.renderPass);
//		renderPassInfo.framebuffer = static_cast<VkFramebuffer>(RenderConfig.framebuffer);
//
//		renderPassInfo.renderArea.offset = { RenderConfig.offset.x,RenderConfig.offset.y };					// 定义加载原点 (加载矩形左上角)
//		renderPassInfo.renderArea.extent = { RenderConfig.extent.Width,RenderConfig.extent.Height };
//
//		/* 配置背景颜色 */
//		renderPassInfo.clearValueCount = static_cast<uint32>(ClearValues.size());
//		renderPassInfo.pClearValues = ClearValues.data();
//
//		return renderPassInfo;
//	}
//
//	//ViewportConfigInfo ScenePass::CreateViewportConfig(const ViewportConfig& Viewport)
//	//{
//	//	ViewportConfigInfo viewport{};
//	//	/* 配置视口信息, 定义管线坐标映射到图像的输出坐标 */
//	//	viewport.viewport.x = static_cast<float>(Viewport.viewport.offset.x);
//	//	viewport.viewport.y = static_cast<float>(Viewport.viewport.offset.y);
//	//	/* 定义视口宽度和高度 */
//	//	viewport.viewport.width = static_cast<float>(Viewport.viewport.extent.Width);
//	//	viewport.viewport.height = static_cast<float>(Viewport.viewport.extent.Height);
//	//	viewport.viewport.minDepth = Viewport.viewportMinDepth;
//	//	viewport.viewport.maxDepth = Viewport.viewportMaxDepth;
//
//	//	/* 定义裁剪矩形, 在窗口裁剪出extent大小 */
//	//	viewport.scissor.offset = { Viewport.scissor.offset.x,Viewport.scissor.offset.y };
//	//	viewport.scissor.extent = { Viewport.scissor.extent.Width,Viewport.scissor.extent.Height };
//
//	//	return viewport;
//	//}
//}