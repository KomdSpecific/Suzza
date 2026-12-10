#pragma once

#ifdef EDITOR
#include <glm/vec3.hpp>

namespace suz
{
	class Render;

	/* ---------- 编辑器自由相机: 右键旋转 / 中键平移 / 滚轮缩放 ---------- */
	class EditorCamera
	{
	public:
		EditorCamera() = default;

		bool Init(Render* InRender);
		void Update(float DeltaTime, bool bHovered);

		/* 设置相机观察中心和观察距离 */
		void FocusOn(const glm::vec3& OrbitCenter, float Radius);
		/* 围绕相机环绕中心点公转 */
		void Rotate(float DeltaYawDegrees, float DeltaPitchDegrees);
		/* 相机沿轨道平移 */
		void MoveOrbitCenter(float DeltaX, float DeltaY);
		/* 滚轮缩放 */
		void ZoomByWheel(float WheelDelta);

	private:
		void SubmitToRender();

		Render* m_render = nullptr;

		glm::vec3 m_orbitCenter{ 0.0f,0.0f,0.0f };			// 相机环绕的中心点
		float m_orbitDistance = -6.0f;						// 相机到环绕中心的距离

		float m_yaw = 0.0f;
		float m_pitch = 0.0f;

		float m_fovRad = 70.0f;								// 视场角 物体放大
		float m_nearClip = 0.1f;
		float m_farClip = 1000.0f;
	};
}
#endif