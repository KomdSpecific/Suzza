#include "MeshComponent.h"
#include "Actor.h"
#include "Scene.h"
#include "RenderContext.h"
#include "Render.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	MeshComponent::MeshComponent()
		: Super()
	{
	}

	MeshComponent::MeshComponent(const std::string& ComponentName)
		: Super(ComponentName)
	{
	}

	MeshComponent::MeshComponent(Actor* OwnerActor, const String& ComponentName)
		: Super(OwnerActor, ComponentName)
	{
	}

	MeshComponent::MeshComponent(Actor* OwnerActor, const String& ComponentName, Mesh* mesh, Material* material)
		: Super(OwnerActor, ComponentName)
	{
		if (!mesh || !material) return;

		/* 注册网格 */
		MeshResourceManager& meshManager = *GetOwnerScene()->GetRenderContext()->meshResourceManager;
		MeshHandle handle = meshManager.LoadMesh(mesh);

		m_meshPair.first = handle;
		m_meshPair.second = meshManager.GetLoadedMesh(handle);

		/* 注册材质 */
		MaterialResourceManager& materialManager = *GetOwnerScene()->GetRenderContext()->materialResourceManager;
		MaterialHandle materialHandle = materialManager.LoadMaterial(material);

		m_materialPair.first = materialHandle;
		m_materialPair.second = materialManager.GetLoadedMaterial(materialHandle);
	}

	MeshComponent::~MeshComponent()
	{
	}

	void MeshComponent::CreateMesh(const MeshHandle& MeshId)
	{
		if (!GetOwnerScene())
		{
			SUZZA_LOG_ERROR("组件未注册Actor或Scene, 加载Mesh失败!");
			return;
		}

		MeshResourceManager& meshManager = *GetOwnerScene()->GetRenderContext()->meshResourceManager;
		Mesh* meshPtr = meshManager.GetLoadedMesh(MeshId);

		if(meshPtr)
		{
			m_meshPair.first = MeshId;
			m_meshPair.second = meshPtr;
		}
	}

	void MeshComponent::CreateMesh(const std::vector<Vertex>& Vertices, const std::vector<uint32>& Indices)
	{
		if (!GetOwnerScene())
		{
			SUZZA_LOG_ERROR("组件未注册Actor或Scene, 加载Mesh失败!");
			return;
		}

		MeshResourceManager& meshManager = *GetOwnerScene()->GetRenderContext()->meshResourceManager;
		MeshHandle handle = meshManager.LoadMesh(Vertices, Indices);

		m_meshPair.first = handle;
		m_meshPair.second = meshManager.GetLoadedMesh(handle);
	}

	void MeshComponent::CreateMesh(Mesh* mesh)
	{
		if (!mesh) return;

		if (!GetOwnerScene())
		{
			SUZZA_LOG_ERROR("组件未注册Actor或Scene, 加载Mesh失败!");
			return;
		}

		MeshResourceManager& meshManager = *GetOwnerScene()->GetRenderContext()->meshResourceManager;
		MeshHandle handle = meshManager.LoadMesh(mesh);

		m_meshPair.first = handle;
		m_meshPair.second = meshManager.GetLoadedMesh(handle);
	}

	void MeshComponent::CreateMaterial(const MaterialHandle& MaterialHandle)
	{
		if (!GetOwnerScene())
		{
			SUZZA_LOG_ERROR("组件未注册Actor或Scene, 加载Material失败!");
			return;
		}

		MaterialResourceManager& materialManager = *GetOwnerScene()->GetRenderContext()->materialResourceManager;
		Material* materialPtr = materialManager.GetLoadedMaterial(MaterialHandle);

		if (materialPtr)
		{
			m_materialPair.first = MaterialHandle;
			m_materialPair.second = materialPtr;
		}
	}

	void MeshComponent::CreateMaterial(Material* material)
	{
		if (!material) return;

		if (!GetOwnerScene())
		{
			SUZZA_LOG_ERROR("组件未注册Actor或Scene, 加载Material失败!");
			return;
		}

		MaterialResourceManager& materialManager = *GetOwnerScene()->GetRenderContext()->materialResourceManager;
		MaterialHandle materialHandle = materialManager.LoadMaterial(material);

		m_materialPair.first = materialHandle;
		m_materialPair.second = materialManager.GetLoadedMaterial(materialHandle);
	}

	void MeshComponent::BeginPlay()
	{
		if (!m_meshPair.second)
		{
			m_meshPair.second = GetOwnerScene()->GetRenderContext()->meshResourceManager->GetLoadedMesh(m_meshPair.first);
		}

		if (!m_materialPair.second)
		{
			m_materialPair.second = GetOwnerScene()->GetRenderContext()->materialResourceManager->GetLoadedMaterial(m_materialPair.first);
		}
	}

	void MeshComponent::Update(float DeltaTime)
	{
		ModelConstant modelConstant{};
		modelConstant.modelMatrix = m_actorOwner->GetActorModelMatrix();
		modelConstant.slotIndex = m_materialPair.second->GetMaterialSlot();

		modelConstant.specularColor = m_specularColor;
		modelConstant.shininess = m_shininess;

		/* 提交Mesh到渲染队列, 能够获取顶点、索引缓冲区 */
		GetOwnerScene()->GetEngineRender()->SubmitMesh(m_meshPair.second->GetRhiMeshHandle(), modelConstant);
	}

	void MeshComponent::Destroy()
	{
	}
}