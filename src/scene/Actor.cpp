#include "Actor.h"
#include "Scene.h"
#include "math/Math.h"

namespace suz
{
	Actor::Actor()
	{
	}

	Actor::Actor(const std::string& Name)
		: m_actorName(Name)
	{
	}

	Actor::Actor(Scene* OwnerScene, const std::string& Name)
		: m_scene(OwnerScene), m_actorName(Name)
	{
	}

	void Actor::BeginPlay()
	{
		for (UniquePtr<Component>& comp : m_components)
		{
			comp->BeginPlay();
		}

		for (auto& childActor : m_childActors)
		{
			childActor->BeginPlay();
		}
	}

	void Actor::Update(float DeltaTime)
	{
		for (UniquePtr<Component>& comp : m_components)
		{
			comp->Update(DeltaTime);
		}

		for (auto& childActor : m_childActors)
		{
			childActor->Update(DeltaTime);
		}
	}

	void Actor::Destroy()
	{
		/* 目前默认销毁子Actor */
		for (auto& childActor : m_childActors)
		{
			childActor->Destroy();
		}
		m_childActors.clear();

		/* 销毁Actor下的组件 */
		for (UniquePtr<Component>& comp : m_components)
		{
			comp->Destroy();
		}

		m_components.clear();

		SetParentActor(nullptr);
		SetOwnerScene(nullptr);
		SetActorStatus(ActorStatus::Destroyed);
	}

	void Actor::SetActorName(const std::string& Name)
	{
		m_actorName = Name;
	}

	const std::string& Actor::GetActorName() const
	{
		return m_actorName;
	}

	void Actor::SetOwnerScene(Scene* OwnerScene)
	{
		m_scene = OwnerScene;

		for (Actor* childActor : m_childActors)
		{
			childActor->SetOwnerScene(OwnerScene);
		}
	}

	void Actor::SetParentActor(Actor* ParentActor)
	{
		m_parentActor = ParentActor;
	}

	Actor* Actor::GetParentActor()
	{
		return m_parentActor;
	}

	void Actor::SetActorStatus(ActorStatus Status)
	{
		m_status = Status;
	}

	const ActorStatus& Actor::GetActorStatus() const
	{
		return m_status;
	}

	bool Actor::RemoveChildActor(Actor* ChildActor)
	{
		for (auto it = m_childActors.begin(); it != m_childActors.end();)
		{
			if (*it == ChildActor)
			{
				m_childActors.erase(it);
				return true;
			}
			else
			{
				it++;
			}
		}

		return false;
	}

	const std::vector<Actor*>& Actor::GetChildActorList() const
	{
		return m_childActors;
	}

	std::vector<Component*>& Actor::GetAllActorComponents()
	{
		return m_exposedComponents;
	}

	void Actor::SetActorLocation(const glm::vec3& NewLocation)
	{
		m_location = NewLocation;
	}

	const glm::vec3& Actor::GetActorLocation() const
	{
		return m_location;
	}

	void Actor::SetActorWorldLocation(const glm::vec3& NewWorldLocation)
	{
		if (!m_parentActor)
		{
			m_location = NewWorldLocation;
			return;
		}

		glm::mat4 parentTransformInverse = glm::inverse(m_parentActor->GetActorWorldTransform());
		glm::vec4 localLocation = parentTransformInverse * glm::vec4(NewWorldLocation, 1.0f);
		m_location = glm::vec3(localLocation);
	}

	const glm::vec3 Actor::GetActorWorldLocation() const
	{
		glm::mat4 worldTransform = GetActorWorldTransform();
		return glm::vec3(worldTransform[3]);
	}

	void Actor::SetActorRotation(const glm::vec3& NewRotation)
	{
		/* 限制旋转设置范围 */
		float rotX = Math::NormalizeAngle(NewRotation.x);
		float rotY = glm::clamp(NewRotation.y, -89.5f, 89.5f);
		float rotZ = Math::NormalizeAngle(NewRotation.z);

		float roll = glm::radians(rotX);
		float pitch = glm::radians(rotY);
		float yaw = glm::radians(rotZ);

		/* 使用游戏坐标轴构造四元数 */
		glm::quat qRoll = glm::angleAxis(-roll, glm::vec3(1, 0, 0));
		glm::quat qPitch = glm::angleAxis(-pitch, glm::vec3(0, 1, 0));
		glm::quat qYaw = glm::angleAxis(yaw, glm::vec3(0, 0, 1));

		m_rotation = glm::normalize(qYaw * qPitch * qRoll);
	}

	const glm::vec3 Actor::GetActorRotation() const
	{
		glm::vec3 euler = glm::vec3(0.0f);

		const glm::quat& quat = m_rotation;

		/* 从游戏坐标四元数反解欧拉角 */
		float sinPitch = 2 * (quat.w * quat.y - quat.z * quat.x);
		if (fabs(sinPitch) >= 1)
		{
			euler.y = -copysign(glm::pi<float>() / 2, sinPitch);
		}
		else
		{
			euler.y = glm::degrees(-asin(sinPitch));
		}

		float sinYaw = 2 * (quat.w * quat.z + quat.x * quat.y);
		float cosYaw = 1 - 2 * (quat.y * quat.y + quat.z * quat.z);
		euler.z = glm::degrees(atan2(sinYaw, cosYaw));

		float sinRoll = 2 * (quat.w * quat.x + quat.y * quat.z);
		float cosRoll = 1 - 2 * (quat.x * quat.x + quat.y * quat.y);
		euler.x = glm::degrees(-atan2(sinRoll, cosRoll));

		return euler;
	}

	void Actor::SetActorQuatRotation(const glm::quat& NewRotation)
	{
		m_rotation = glm::normalize(NewRotation);
	}

	const glm::quat& Actor::GetActorQuatRotation() const
	{
		return m_rotation;
	}

	void Actor::SetActorScale(const glm::vec3& NewScale)
	{
		m_scale = NewScale;
	}

	const glm::vec3& Actor::GetActorScale() const
	{
		return m_scale;
	}

	glm::vec3 Actor::GetActorForwardVector() const
	{
		const glm::quat& actorRot = GetActorQuatRotation();
		return glm::normalize(actorRot * glm::vec3(1.0f, 0.0f, 0.0f));
	}

	glm::vec3 Actor::GetActorRightVector() const
	{
		const glm::quat& actorRot = GetActorQuatRotation();
		return glm::normalize(actorRot * glm::vec3(0.0f, 1.0f, 0.0f));
	}

	glm::vec3 Actor::GetActorUpVector() const
	{
		const glm::quat& actorRot = GetActorQuatRotation();
		return glm::normalize(actorRot * glm::vec3(0.0f, 0.0f, 1.0f));
	}

	const glm::mat4 Actor::GetActorLocalTransform() const
	{
		glm::mat4 matTranslate = glm::translate(glm::mat4(1.0f), m_location);
		glm::mat4 matRotate = glm::mat4(m_rotation);
		glm::mat4 matScale = glm::scale(glm::mat4(1.0f), m_scale);

		/* 计算顺序: 平移 * 旋转 * 缩放 */
		return matTranslate * matRotate * matScale;
	}

	const glm::mat4 Actor::GetActorWorldTransform() const
	{
		if (m_parentActor)
		{
			glm::mat4 parentTransform = m_parentActor->GetActorWorldTransform();
			glm::mat4 localTransform = GetActorLocalTransform();
			return parentTransform * localTransform;
		}
		else
		{
			return GetActorLocalTransform();
		}
	}

	const glm::mat4 Actor::GetActorModelMatrix() const
	{
		return GetActorWorldTransform();
	}

	Scene* Actor::GetOwnerScene()
	{
		return m_scene;
	}
}