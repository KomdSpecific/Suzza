#pragma once

#include "DrawList.h"

namespace suz
{
	class Mesh;
	class PipelineLayout;
	class Pipeline;
	class CommandContext;
	class BufferContext;
	class Descriptor;

	class BindlessSlotsAllocator;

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

		void Draw(float DeltaTime);

	private:

		void UpdateModelTransform();
		void UpdateIllumerateInfo();

		CommandContext* m_commandContext;
		BufferContext* m_bufferContext;
		Descriptor* m_descriptor;

		BindlessSlotsAllocator& m_bindlessSlotsAllocator;

		PipelineLayout* m_defaultPipelineLayout;
		Pipeline* m_defaultPipeline;

		Pipeline* m_gridPipeline;

		/* 渲染网格、材质等实体的列表 */
		DrawList m_drawList = {};

		/* 描述符上传数据 */
		CameraViewportInfo m_cameraViewportInfo = {};
		IlluminateArrayInfo m_illuminateArrayInfo = {};

		UniquePtr<FrameContext> m_frameContext = nullptr;
		UniquePtr<ScenePass> m_scenePass = nullptr;

	public:
		ScenePass* GetScenePass();
	};
}