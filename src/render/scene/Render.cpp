#include "Render.h"
#include "RenderContext.h"
#include "FrameContext.h"
#include "ScenePass.h"
#include "ModelResourceManager.h"
#include "RenderDevice.h"
#include "VulkanResourceManager.h"

#include "debug/SuzzaLog.h"

#include <glm/gtc/matrix_transform.hpp>

namespace suz
{
	Render::Render(RenderContext& Context)
		: m_renderContext(&Context),
		m_renderDevice(Context.renderDevice),
		m_bindlessSlotsAllocator(Context.bindlessSlotsAllocator)
	{
		VulkanResourceManager& vkManager = *Context.vulkanResourceManager;
		Device* device = vkManager.GetDevice();
		SyncObject* syncObject = vkManager.GetSyncObject();

		m_swapChain = vkManager.GetSwapChain();
		m_renderPass = vkManager.GetDefaultRenderPass();

		m_commandContext = vkManager.GetCommandContext();
		m_bufferContext = vkManager.GetBufferContext();
		m_descriptor = vkManager.GetDescriptor();

		m_defaultPipelineLayout = vkManager.GetPipelineLayout("DefaultScenePipelineLayout");
		m_defaultPipeline = vkManager.GetDefaultPipeline();
		m_gridPipeline = vkManager.GetGridPipeline();

		m_sceneViewportPipeline = vkManager.GetSceneViewportPipeline();
		m_sceneViewportGridPipeline = vkManager.GetSceneViewportGridPipeline();
		if (!m_sceneViewportPipeline || !m_sceneViewportGridPipeline)
		{
			SUZZA_LOG_ERROR("SceneViewport 管线创建失败, 将退回默认渲染!");
		}

		m_frameContext = std::make_unique<FrameContext>(device, m_swapChain, m_commandContext, syncObject);
		//m_scenePass = std::make_unique<ScenePass>();
	}

	Render::~Render()
	{
	}

	void Render::SubmitMesh(RhiMeshHandle TargetMesh, const ModelConstant& Constant)
	{
		if (!TargetMesh.IsValid()) return;

		m_drawList.SubmitMesh(TargetMesh, Constant);
	}

	void Render::SubmitCameraViewport(const CameraViewportInfo& ViewportInfo)
	{
		m_cameraViewportInfo = ViewportInfo;
	}

	void Render::SubmitIlluminate(const IlluminateInfo& Illuminate)
	{
		uint32 index = m_illuminateArrayInfo.lightCount;

		m_illuminateArrayInfo.lights[index] = Illuminate;
		m_illuminateArrayInfo.lightCount++;
	}

	void Render::CreateSceneViewport(RhiExtent2D SceneViewportSize)
	{
		if (!m_renderDevice || SceneViewportSize.Width == 0 || SceneViewportSize.Height == 0)
			return;

		/* 保证参数不超过交换链大小 */
		RhiExtent2D swapChainExtent = m_renderDevice->GetSwapChainExtent();
		RhiExtent2D finalExtent{
			std::min(swapChainExtent.Width,SceneViewportSize.Width),
			std::min(swapChainExtent.Height,SceneViewportSize.Height)
		};
		m_sceneViewportExtent = finalExtent;

		RenderTargetDesc desc{};
		desc.offset = { 0,0 };
		desc.extent = finalExtent;
		desc.colorFormat = m_renderDevice->GetSwapChainFormat();
		desc.depthFormat = m_renderDevice->GetDepthImageFormat();				// 当前选择使用的格式与主帧缓冲深度格式相同
		desc.bRegisterUI = true;

		/* 尺寸变化: 等 GPU 空闲后整组重建 */
		m_renderDevice->WaitGPU();

		/* 创建场景视图对象并保存句柄 */
		for (usize i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			if (m_renderHandles[i].IsValid())
			{
				m_renderDevice->DestroyRenderTarget(m_renderHandles[i]);
			}

			m_renderHandles[i] = m_renderDevice->CreateRenderTarget(desc);
		}
	}

	void Render::ReCreateSceneViewport(RhiExtent2D SceneViewportSize)
	{
		if (!m_renderDevice || SceneViewportSize.Width == 0 || SceneViewportSize.Height == 0)
			return;

		/* 保证参数不超过交换链大小 */
		RhiExtent2D swapChainExtent = m_renderDevice->GetSwapChainExtent();
		RhiExtent2D finalExtent{
			std::min(swapChainExtent.Width,SceneViewportSize.Width),
			std::min(swapChainExtent.Height,SceneViewportSize.Height)
		};

		/* 渲染目标大小是否和新的大小相同 */
		if (m_sceneViewportExtent == finalExtent) return;

		/* 尺寸变化: 等 GPU 空闲后整组重建 */
		m_renderDevice->WaitGPU();

		for (usize i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			if (m_renderHandles[i].IsValid())
			{
				m_renderDevice->ResizeRenderTarget(m_renderHandles[i], finalExtent);
			}
		}
		m_sceneViewportExtent = finalExtent;
	}

	UITextureId Render::GetSceneViewportTextureId()
	{
		if (!m_renderDevice || !m_frameContext) return INVALID_TEXTURE_ID;

		const RenderTargetHandle& currentRenderTarget = m_renderHandles[m_frameContext->GetFrameIndex()];
		return m_renderDevice->GetRenderTargetTextureId(currentRenderTarget);
	}

	float Render::GetViewportAspect() const
	{
		/* 编辑器在跑: 获取视口的宽高比 */
		float viewportAspect = m_sceneViewportExtent.Height > 0 ?
			static_cast<float>(m_sceneViewportExtent.Width) / static_cast<float>(m_sceneViewportExtent.Height) : 0.0f;
		if (viewportAspect > 0.0f)
			return viewportAspect;

		/* 无编辑器: 获取交换链的宽高比 */
		RhiExtent2D swapChainExtent = m_renderDevice->GetSwapChainExtent();
		return swapChainExtent.Height > 0 ?
			static_cast<float>(swapChainExtent.Width) / static_cast<float>(swapChainExtent.Height) : 1.0f;
	}

	void Render::DestroySceneViewport()
	{
		for (usize i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			if (m_renderHandles[i].IsValid())
			{
				m_renderDevice->DestroyRenderTarget(m_renderHandles[i]);
				m_renderHandles[i] = RenderTargetHandle();
			}
		}

		m_sceneViewportExtent = { 0,0 };
	}

	void Render::Draw()
	{
		struct DrawListCleanerGuard
		{
			~DrawListCleanerGuard() { drawList.Clear(); }

			DrawList& drawList;
		} drawListCleaner{ m_drawList };

		/* 1. 开启新的一帧 */
		if (!m_frameContext->BeginFrame())
		{
			SUZZA_LOG_ERROR("本帧建立失败, 提交已作废!");
			return;
		}
		/* 2. 释放上一帧的纹理插槽 */
		m_renderContext->bindlessSlotsAllocator->ReleaseSlots();
		/* 拷贝摄像机矩阵数据到uniform缓冲区映射内存 */
		UpdateModelTransform();
		UpdateIllumerateInfo();

		uint32 frameIndex = m_frameContext->GetFrameIndex();
		VkExtent2D extent = m_swapChain->GetSwapChainExtent();
		/* 主交换链渲染目标 */
		RenderTargetInfo swapChainRenderInfo{};
		swapChainRenderInfo.renderPass = m_renderPass->GetRenderPass();
		swapChainRenderInfo.framebuffer = m_swapChain->GetFrameBuffer(m_frameContext->GetImageIndex()).GetFrameBuffer();
		swapChainRenderInfo.offset = { 0,0 };
		swapChainRenderInfo.extent = { extent.width,extent.height };

		/* 配置背景颜色 */
		ClearValue clear{};
		clear.color = { 0.0f,0.0f,0.0f,1.0f };									// 设置颜色清除值 (背景颜色)
		clear.depth = 1.0f; clear.stencil = 0;									// 深度 + 模板清除值

		/* 上传的描述符集列表 */
		Vector<uint64> descriptorSets = {
			reinterpret_cast<uint64>(m_descriptor->GetCameraDescriptorSetElement(frameIndex)),
			reinterpret_cast<uint64>(m_descriptor->GetLightDescriptorSetElement(frameIndex)),
			reinterpret_cast<uint64>(m_descriptor->GetBindlessDescriptorSets())
		};

		/* 3. 记录命令缓冲, 传入图像索引 */
		VkCommandBuffer currentCommandBuffer = m_commandContext->GetCommandBuffer()[frameIndex];

		bool bUseSceneViewport = m_renderDevice &&
			m_renderDevice->HasSceneViewportTarget() &&
			m_renderHandles[frameIndex].IsValid() &&
			m_sceneViewportPipeline && m_sceneViewportGridPipeline;

		//m_scenePass->BeginRecordCommandBuffer(currentCommandBuffer);
		//if (bUseSceneViewport)
		//{
		//	/* 组装视图场景stage */
		//	Vector<DrawStage> stages(2);
		//	stages[0] = { m_defaultPipelineLayout, m_sceneViewportPipeline,&m_drawList,nullptr,0 };

		//	glm::mat4 gridViewProjectionMatrix = glm::inverse(m_cameraViewportInfo.projectionMatrix * m_cameraViewportInfo.viewMatrix);
		//	stages[1] = { m_defaultPipelineLayout, m_sceneViewportGridPipeline,nullptr,&gridViewProjectionMatrix,sizeof(glm::mat4) };

		//	/* pass 0: 场景 → 离屏 RT, 不画 UI, 否则导致编辑器嵌套 */
		//	m_scenePass->RecordPassCommandBuffer(
		//		currentCommandBuffer,
		//		/* 离屏渲染目标 */m_renderDevice->GetRenderTargetInfo(m_renderHandles[frameIndex]),
		//		/* 视口配置信息 */CreateViewportConfig(m_renderDevice->GetRenderTargetExtent(m_renderHandles[frameIndex])),
		//		descriptorSets,
		//		stages,
		//		clearValues,
		//		false
		//	);

		//	/* pass 1: 只画 UI → 交换链 (pass 0→1 的同步由离屏 pass 的第二条依赖保证) */
		//	m_scenePass->RecordPassCommandBuffer(
		//		currentCommandBuffer,
		//		swapChainRenderInfo,
		//		CreateViewportConfig({ extent.width,extent.height }),
		//		{},
		//		{},
		//		clearValues,
		//		true
		//	);
		//}
		//else
		//{
		//	/* 组装 stage */
		//	Vector<DrawStage> stages(2);
		//	stages[0] = { m_defaultPipelineLayout, m_defaultPipeline,&m_drawList,nullptr,0 };

		//	glm::mat4 gridViewProjectionMatrix = glm::inverse(m_cameraViewportInfo.projectionMatrix * m_cameraViewportInfo.viewMatrix);
		//	stages[1] = { m_defaultPipelineLayout, m_gridPipeline,nullptr,&gridViewProjectionMatrix,sizeof(glm::mat4) };

		//	/* 面板关闭/无设备: 退回单 pass, 行为和改造前一致 */
		//	m_scenePass->RecordPassCommandBuffer(
		//		currentCommandBuffer,
		//		swapChainRenderInfo,
		//		CreateViewportConfig({ extent.width,extent.height }),
		//		descriptorSets,
		//		stages,
		//		clearValues,
		//		true
		//	);
		//}
		//m_scenePass->EndRecordCommandBuffer(currentCommandBuffer);
		m_renderDevice->BeginRecordCommandBuffer(currentCommandBuffer);
		if (bUseSceneViewport)
		{
			/* 组装视图场景stage */
			Vector<DrawStageDesc> stages(2);
			stages[0] = { m_defaultPipelineLayout->GetPipelineLayout(),m_sceneViewportPipeline->GetGraphicsPipeline(),nullptr,0,
			m_drawList.GetDrawQueue(),m_drawList.GetInstanceCount() };

			glm::mat4 gridViewProjectionMatrix = glm::inverse(m_cameraViewportInfo.projectionMatrix * m_cameraViewportInfo.viewMatrix);
			stages[1] = { m_defaultPipelineLayout->GetPipelineLayout(), m_sceneViewportGridPipeline->GetGraphicsPipeline(),&gridViewProjectionMatrix,sizeof(glm::mat4) };

			/* pass 0: 场景 → 离屏 RT, 不画 UI, 否则导致编辑器嵌套 */
			m_renderDevice->RecordPassCommandBuffer(
				currentCommandBuffer,
				/* 离屏渲染目标 */m_renderDevice->GetRenderTargetInfo(m_renderHandles[frameIndex]),
				/* 视口配置信息 */CreateViewportConfig(m_renderDevice->GetRenderTargetExtent(m_renderHandles[frameIndex])),
				descriptorSets,
				stages,
				clear,
				false
			);

			/* pass 1: 只画 UI → 交换链 (pass 0→1 的同步由离屏 pass 的第二条依赖保证) */
			m_renderDevice->RecordPassCommandBuffer(
				currentCommandBuffer,
				swapChainRenderInfo,
				CreateViewportConfig({ extent.width,extent.height }),
				{},
				{},
				clear,
				true
			);
		}
		else
		{
			/* 组装 stage */
			Vector<DrawStageDesc> stages(2);
			stages[0] = { m_defaultPipelineLayout->GetPipelineLayout(), m_defaultPipeline->GetGraphicsPipeline(),nullptr,0,
			m_drawList.GetDrawQueue(),m_drawList.GetInstanceCount() };

			glm::mat4 gridViewProjectionMatrix = glm::inverse(m_cameraViewportInfo.projectionMatrix * m_cameraViewportInfo.viewMatrix);
			stages[1] = { m_defaultPipelineLayout->GetPipelineLayout(), m_gridPipeline->GetGraphicsPipeline(),&gridViewProjectionMatrix,sizeof(glm::mat4)};

			/* 面板关闭/无设备: 退回单 pass, 行为和改造前一致 */
			m_renderDevice->RecordPassCommandBuffer(
				currentCommandBuffer,
				swapChainRenderInfo,
				CreateViewportConfig({ extent.width,extent.height }),
				descriptorSets,
				stages,
				clear,
				true
			);
		}
		m_renderDevice->EndRecordCommandBuffer(currentCommandBuffer);

		/* 4. 提交命令缓冲 */
		VkSemaphore submitSemaphore;
		if (!m_frameContext->SubmitFrame(submitSemaphore))
		{
			SUZZA_LOG_ERROR("当前帧提交图形队列失败, 当前帧作废!");
			return;
		}

		/* 5. 提交交换链图像到呈现队列, 最终在屏幕上显示 */
		if (!m_frameContext->PresentFrame(submitSemaphore))
		{
			SUZZA_LOG_ERROR("当前帧提交呈现队列失败, 当前帧作废!");
		}
	}

	void Render::UpdateModelTransform()
	{
		/* 将摄像机数据传入映射内存 */
		memcpy(
			m_bufferContext->GetCameraUniformBuffersMapped()[m_frameContext->GetFrameIndex()],
			&m_cameraViewportInfo,
			sizeof(m_cameraViewportInfo));
	}

	void Render::UpdateIllumerateInfo()
	{
		/* 将光照数据传入映射内存 */
		memcpy(
			m_bufferContext->GetLightUniformBuffersMapped()[m_frameContext->GetFrameIndex()],
			&m_illuminateArrayInfo,
			sizeof(m_illuminateArrayInfo));

		/* 重置光源数组值 */
		memset(&m_illuminateArrayInfo, 0, sizeof(m_illuminateArrayInfo));
	}

	ViewportConfig Render::CreateViewportConfig(RhiExtent2D Extent)
	{
		ViewportConfig viewportConfig{};
		viewportConfig.viewport.offset = { 0,0 };
		viewportConfig.viewport.extent = Extent;
		viewportConfig.viewportMinDepth = 0.0f;
		viewportConfig.viewportMaxDepth = 1.0f;
		viewportConfig.scissor.offset = { 0,0 };
		viewportConfig.scissor.extent = Extent;

		return viewportConfig;
	}

	/*ScenePass* Render::GetScenePass()
	{
		return m_scenePass.get();
	}*/
}