#pragma once

#include "Component.h"
#include "Mesh.h"
#include "Material.h"
#include "macros/ReflectMacros.h"
#include "ModelResourceManager.h"
#include "MeshComponent.generated.h"

namespace suz
{
	class MeshComponent : public Component
	{
		SUZZA_REFLECT_CLASS()
		COMPONENT(MeshComponent)
	public:
		MeshComponent();
		MeshComponent(const std::string& ComponentName);
		MeshComponent(Actor* OwnerActor, const String& ComponentName);
		MeshComponent(Actor* OwnerActor, const String& ComponentName, Mesh* mesh, Material* material);
		~MeshComponent();

		void CreateMesh(const MeshHandle& MeshId);
		void CreateMesh(const std::vector<Vertex>& Vertices, const std::vector<uint32>& Indices);
		void CreateMesh(Mesh* mesh);

		void CreateMaterial(const MaterialHandle& MaterialHandle);
		void CreateMaterial(Material* material);

		virtual void BeginPlay() override;
		virtual void Update(float DeltaTime) override;
		virtual void Destroy() override;

	private:
		std::pair<MeshHandle, Mesh*> m_meshPair = {};
		std::pair<MaterialHandle, Material*> m_materialPair = {};

		SUZZA_PROPERTY(Editability::Editable)
		glm::vec3 m_specularColor = glm::vec3(1.0f);

		SUZZA_PROPERTY(Editability::Editable)
		float m_shininess = 32.0f;
	};
}