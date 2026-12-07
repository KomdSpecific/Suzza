#include "CameraComponent.h"
#include "Actor.h"
#include "Scene.h"
#include "Render.h"
#include "math/Math.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

namespace suz
{
	CameraComponent::CameraComponent()
		: Super()
	{
	}

	CameraComponent::CameraComponent(const std::string& ComponentName)
		: Super(ComponentName)
	{
	}

	CameraComponent::CameraComponent(Actor* OwnerActor, const std::string& ComponentName)
		: Super(OwnerActor, ComponentName)
	{
	}

	void CameraComponent::BeginPlay()
	{
	}

	void CameraComponent::Update(float DeltaTime)
	{
		Render* render = GetOwnerScene()->GetEngineRender();

		CameraViewportInfo viewportInfo{};
		viewportInfo.cameraWorldLocation = glm::vec4(m_actorOwner->GetActorWorldLocation(), 1.0f);
		viewportInfo.viewMatrix = GetViewMatrix();
		viewportInfo.projectionMatrix = GetProjectionMatrix(render->GetViewportAspect());

		viewportInfo.projectionMatrix[1][1] *= -1;

		render->SubmitCameraViewport(viewportInfo);
	}

	void CameraComponent::Destroy()
	{
	}

	glm::mat4 CameraComponent::GetViewMatrix() const
	{
		const glm::vec3& worldLocation = m_actorOwner->GetActorWorldLocation();
		const glm::vec3& forward = m_actorOwner->GetActorForwardVector();		// 偏航角 左右摇头 水平旋转
		const glm::vec3& up = m_actorOwner->GetActorUpVector();

		/* 返回: 世界坐标看向前方单位向量的目标 */
		return Math::GameSceneLookAt(worldLocation, worldLocation + forward, up);
	}

	glm::mat4 CameraComponent::GetProjectionMatrix(float Aspect) const
	{
		return glm::perspectiveRH_ZO(glm::radians(m_fovRad), Aspect, m_nearClip, m_farClip);
	}
}