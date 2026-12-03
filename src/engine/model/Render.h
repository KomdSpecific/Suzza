#pragma once

#include "DrawList.h"
#include "RhiTypes.h"
#include "macros/VkMacro.h"

namespace suz
{
	class Mesh;
	class PipelineLayout;
	class Pipeline;
	class RenderPass;
	class SwapChain;
	class CommandContext;
	class BufferContext;
	class Descriptor;

	class BindlessSlotsAllocator;

	class IRenderDevice;

	class FrameContext;
	class ScenePass;

	class Render
	{
	public:
		Render();
		~Render();

		void SubmitMesh(Mesh* TargetMesh, const ModelConstant& Constant);
		void SubmitCameraViewport(const CameraViewportInfo& ViewportInfo);
		void SubmitIlluminate(const IlluminateInfo& Illuminate);

		void CreateSceneViewport(RhiExtent2D SceneViewportSize);
		void ReCreateSceneViewport(RhiExtent2D SceneViewportSize);
		UITextureId GetSceneViewportTextureId();
		float GetViewportAspect() const;
		void DestroySceneViewport();

		void Draw();

	private:
		void UpdateModelTransform();
		void UpdateIllumerateInfo();

		ViewportConfig CreateViewportConfig(RhiExtent2D Extent);

		RenderPass* m_renderPass;
		SwapChain* m_swapChain;
		CommandContext* m_commandContext;
		BufferContext* m_bufferContext;
		Descriptor* m_descriptor;

		/* 默认管线布局 */
		PipelineLayout* m_defaultPipelineLayout;
		/* 默认渲染管线(默认主管线、世界网格管线) */
		Pipeline* m_defaultPipeline;
		Pipeline* m_gridPipeline;

		/* 场景视图管线 */
		Pipeline* m_sceneViewportPipeline;
		Pipeline* m_sceneViewportGridPipeline;

		/* 纹理插槽 */
		BindlessSlotsAllocator& m_bindlessSlotsAllocator;

#pragma region SCENE_VIEWPORT_RESOURCE
		/* 抽象渲染后端 */
		IRenderDevice* m_renderDevice = nullptr;

		Array<RenderTargetHandle, MAX_FRAMES_IN_FLIGHT> m_renderHandles = {};		// 离屏渲染句柄
		RhiExtent2D m_sceneViewportExtent = { 0,0 };					// 缓存场景视图大小

#pragma endregion

		/* 渲染网格、材质等实体的列表 */
		DrawList m_drawList = {};

		/* 描述符上传数据 */
		CameraViewportInfo m_cameraViewportInfo = {};
		IlluminateArrayInfo m_illuminateArrayInfo = {};

		UniquePtr<FrameContext> m_frameContext = nullptr;
		UniquePtr<ScenePass> m_scenePass = nullptr;

	public:
		ScenePass* GetScenePass();

		inline void SetRenderDevice(IRenderDevice* RenderDevice) { m_renderDevice = RenderDevice; }
	};
}