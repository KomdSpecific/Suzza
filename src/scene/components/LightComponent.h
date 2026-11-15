#pragma once

#include "Component.h"
#include "macros/ReflectMacros.h"
#include "LightComponent.generated.h"

#include <glm/vec3.hpp>

namespace suz
{
	class LightComponent : public Component
	{
		SUZZA_REFLECT_CLASS()
		COMPONENT(LightComponent)
	public:
		LightComponent();
		LightComponent(const String& ComponentName);

		virtual void BeginPlay() override;
		virtual void Update(float DeltaTime) override;
		virtual void Destroy() override;

		glm::vec3 GetOwnerWorldLocation() const;

		SUZZA_FUNCTION(m_lightColor, EFunctionType::SetterFunc)
		void SetLightColor(const glm::vec3& InColor);
		SUZZA_FUNCTION(m_lightColor, EFunctionType::GetterFunc)
		const glm::vec3& GetLightColor() const;

	private:
		SUZZA_PROPERTY(Editability::Editable)
		glm::vec3 m_lightColor = glm::vec3(1.0f);
	};
}