#pragma once

#include "DrawList.h"
#include "RhiTypes.h"
#include "macros/DrawingConfigMacro.h"

namespace suz
{
	struct RenderContext;

	class BindlessSlotsAllocator;
	class IRenderDevice;

	class Render
	{
	public:
		Render(RenderContext* Context);
		~Render();

		void SubmitMesh(RhiMeshHandle TargetMesh, const ModelConstant& Constant);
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

		RenderContext* m_renderContext;

		/* 非透明渲染管线句柄, 交给后端解释 */
		void* m_defaultPipelineLayout = nullptr;
		void* m_defaultPipeline = nullptr;
		void* m_gridPipeline = nullptr;
		void* m_sceneViewportPipeline = nullptr;
		void* m_sceneViewportGridPipeline = nullptr;

		/* 纹理插槽 */
		BindlessSlotsAllocator* m_bindlessSlotsAllocator;

#pragma region SCENE_VIEWPORT_RESOURCE
		/* 抽象渲染后端 */
		IRenderDevice* m_renderDevice;

		Array<RenderTargetHandle, MAX_FRAMES_IN_FLIGHT> m_renderHandles = {};		// 离屏渲染句柄
		RhiExtent2D m_sceneViewportExtent = { 0,0 };					// 缓存场景视图大小

#pragma endregion

		/* 渲染网格、材质等实体的列表 */
		DrawList m_drawList = {};

		/* 描述符上传数据 */
		CameraViewportInfo m_cameraViewportInfo = {};
		IlluminateArrayInfo m_illuminateArrayInfo = {};
	};
}