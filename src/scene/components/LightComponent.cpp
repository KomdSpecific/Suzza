#include "LightComponent.h"
#include "Actor.h"
#include "Engine.h"
#include "model/Render.h"

namespace suz
{
	LightComponent::LightComponent()
	{
	}

	LightComponent::LightComponent(const String& ComponentName)
		: Super(ComponentName)
	{
	}

	void LightComponent::BeginPlay()
	{
	}

	void LightComponent::Update(float DeltaTime)
	{
		IlluminateInfo illuminate{};
		illuminate.lightColor = glm::vec4(m_lightColor, 1.0f);
		illuminate.lightLocation = glm::vec4(GetOwnerWorldLocation(), 1.0f);

		Engine::GetEngineInstance().GetRender()->SubmitIlluminate(illuminate);
	}

	void LightComponent::Destroy()
	{
	}

	glm::vec3 LightComponent::GetOwnerWorldLocation() const
	{
		return m_actorOwner->GetActorWorldLocation();
	}

	void LightComponent::SetLightColor(const glm::vec3& InColor)
	{
		m_lightColor = InColor;
	}

	const glm::vec3& LightComponent::GetLightColor() const
	{
		return m_lightColor;
	}
}