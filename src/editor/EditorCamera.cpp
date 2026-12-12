#ifdef EDITOR

#include "EditorCamera.h"
#include "Render.h"
#include "math/Math.h"

#include <glm/gtc/matrix_transform.hpp>

namespace suz
{
	bool EditorCamera::Init(Render* InRender)
	{
		m_render = InRender;

		return true;
	}

	void EditorCamera::Update(float DeltaTime, bool bHovered)
	{
		if (m_render && bHovered)
		{
		}

		/* 提交视口的摄像机数据 */
		SubmitToRender();
	}

	void EditorCamera::FocusOn(const glm::vec3& OrbitCenter, float Radius)
	{
		m_orbitCenter = OrbitCenter;
		m_orbitDistance = std::max(Radius * 3.0f, 1.0f);
	}

	void EditorCamera::Rotate(float DeltaYawDegrees, float DeltaPitchDegrees)
	{
		m_yaw += DeltaYawDegrees;
		/* 限制俯仰, 防止过渡旋转 */
		m_pitch = glm::clamp(m_pitch - DeltaPitchDegrees, -89.0f, 89.0f);
	}

	void EditorCamera::MoveOrbitCenter(float DeltaX, float DeltaY)
	{
		const float yawRadians = glm::radians(m_yaw);
		const glm::vec3 forward = glm::normalize(glm::vec3(cosf(yawRadians), sinf(yawRadians), 0.0f));
		const glm::vec3 right = glm::normalize(glm::cross({ 0.0f,0.0f,1.0f }, forward));

		const float speed = m_orbitDistance * 0.0015f;
		/* 通过更改相机环绕中心实现相机移动 */
		m_orbitCenter -= right * (DeltaX * speed);
		m_orbitCenter += forward * (DeltaY * speed);
	}

	void EditorCamera::ZoomByWheel(float WheelDelta)
	{
		m_orbitDistance = glm::clamp(m_orbitDistance * pow(0.9f, WheelDelta), 0.2f, 200.0f);
	}
	
	void EditorCamera::SubmitToRender()
	{
		if (!m_render) return;

		/* 把角度转成弧度 */
		const float yawRadians = glm::radians(m_yaw);
		const float pitchRadians = glm::radians(m_pitch);

		const glm::vec3 offset = {
			m_orbitDistance * cosf(pitchRadians) * cosf(yawRadians),
			m_orbitDistance * cosf(pitchRadians) * sinf(yawRadians),
			m_orbitDistance * sinf(pitchRadians)
		};
		const glm::vec3 location = m_orbitCenter + offset;

		CameraViewportInfo viewportInfo{};
		viewportInfo.cameraWorldLocation = glm::vec4(location, 1.0f);
		viewportInfo.viewMatrix = Math::GameSceneLookAt(location, m_orbitCenter, glm::vec3(0.0f, 0.0f, 1.0f));
		viewportInfo.projectionMatrix = glm::perspectiveRH_ZO(glm::radians(m_fovRad), m_render->GetViewportAspect(), m_nearClip, m_farClip);

		viewportInfo.projectionMatrix[1][1] *= -1.0f;

		m_render->SubmitCameraViewport(viewportInfo);
	}
}
#endif
