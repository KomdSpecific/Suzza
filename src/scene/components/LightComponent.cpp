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
		illuminate.lightColor = m_lightColor;
		illuminate.lightLocation = GetOwnerWorldLocation();
		illuminate.lightRadius = m_radius;
		illuminate.lightIntensity = m_intensity;

		illuminate.Kc = m_Kc;
		illuminate.Kl = m_Kl;
		illuminate.Kq = m_Kq;

		Engine::GetEngineInstance().GetRender()->SubmitIlluminate(illuminate);
	}

	void LightComponent::Destroy()
	{
	}

	glm::vec3 LightComponent::GetOwnerWorldLocation() const
	{
		if (!m_actorOwner) return glm::vec3(0.0f);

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