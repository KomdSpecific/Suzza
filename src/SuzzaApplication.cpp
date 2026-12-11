#include "SuzzaApplication.h"
#include "Mesh.h"
#include "ModelResourceManager.h"
#include "RenderContext.h"
#include "RenderDevice.h"
#include "actor/PlayerController.h"
#include "components/MeshComponent.h"
#include "components/CameraComponent.h"
#include "components/LightComponent.h"
#include "file/FileSystem.h"

bool SuzzaApplication::Init()
{
	const std::vector<suz::ModelVertexData> vertices = {
		/* 纹理读取从左上角开始画N字 */
		// -------- 面1：+X面（向前面，X=+0.5f）4顶点
		{{ 0.5f, -0.5f, -0.5f }, {1,1,1}, {1, 0, 0}, { 0,0 }},
		{{ 0.5f,  0.5f, -0.5f }, {1,1,1}, {1, 0, 0}, { 1,0 }},
		{{ 0.5f,  0.5f,  0.5f }, {1,1,1}, {1, 0, 0}, {1,1}},
		{{ 0.5f, -0.5f,  0.5f }, {1,1,1}, {1, 0, 0}, {0,1}},

		// -------- 面2：‑X面（朝后，X=-0.5f）
		{{-0.5f, -0.5f, -0.5f }, {1,1,1}, {-1, 0, 0}, {0,1}},
		{{-0.5f,  0.5f, -0.5f }, {1,1,1}, {-1, 0, 0}, {1,1}},
		{{-0.5f,  0.5f,  0.5f }, {1,1,1}, {-1, 0, 0}, {1,0}},
		{{-0.5f, -0.5f,  0.5f }, {1,1,1}, {-1, 0, 0}, {0,0}},

		// -------- 面3：+Y面（向右，Y=+0.5f）
		{{-0.5f,  0.5f, -0.5f }, {1,1,1}, {0, 1, 0}, {0,0}},
		{{ 0.5f,  0.5f, -0.5f }, {1,1,1}, {0, 1, 0}, {1,0}},
		{{ 0.5f,  0.5f,  0.5f }, {1,1,1}, {0, 1, 0}, {1,1}},
		{{-0.5f,  0.5f,  0.5f }, {1,1,1}, {0, 1, 0}, {0,1}},

		// -------- 面4：‑Y面（向左，Y=-0.5f）
		{{-0.5f, -0.5f, -0.5f }, {1,1,1}, {0, -1, 0}, {0,0}},
		{{ 0.5f, -0.5f, -0.5f }, {1,1,1}, {0, -1, 0}, {1,0}},
		{{ 0.5f, -0.5f,  0.5f }, {1,1,1}, {0, -1, 0}, {1,1}},
		{{-0.5f, -0.5f,  0.5f }, {1,1,1}, {0, -1, 0}, {0,1}},

		// -------- 面5：+Z面（顶面，Z=+0.5f）
		{{-0.5f, -0.5f,  0.5f }, {1,1,1}, {0, 0, 1}, {0,0}},
		{{ 0.5f, -0.5f,  0.5f }, {1,1,1}, {0, 0, 1}, {1,0}},
		{{ 0.5f,  0.5f,  0.5f }, {1,1,1}, {0, 0, 1}, {1,1}},
		{{-0.5f,  0.5f,  0.5f }, {1,1,1}, {0, 0, 1}, {0,1}},

		// -------- 面6：‑Z面（底面，Z=-0.5f）
		{{-0.5f, -0.5f, -0.5f }, {1,1,1}, {0, 0, -1}, {0,0}},
		{{ 0.5f, -0.5f, -0.5f }, {1,1,1}, {0, 0, -1}, {1,0}},
		{{ 0.5f,  0.5f, -0.5f }, {1,1,1}, {0, 0, -1}, {1,1}},
		{{-0.5f,  0.5f, -0.5f }, {1,1,1}, {0, 0, -1}, {0,1}},
	};

	const std::vector<suz::uint32> indices =
	{
		//前面 (0,1,2), (0,2,3)
		0,1,2, 0,2,3,
		//后面 (4,5,6), (4,6,7)
		4,5,6, 4,6,7,
		//左面 (8,9,10), (8,10,11)
		8,9,10, 8,10,11,
		//右面 (12,13,14), (12,14,15)
		12,13,14, 12,14,15,
		//底面 (16,17,18), (16,18,19)
		16,17,18, 16,18,19,
		//顶面 (20,21,22), (20,22,23)
		20,21,22, 20,22,23
	};

	suz::MeshResourceManager& meshManager = *GetScene()->GetRenderContext()->meshResourceManager;
	suz::MaterialResourceManager& materialManager = *GetScene()->GetRenderContext()->materialResourceManager;

	suz::RenderContext* context = GetScene()->GetRenderContext();
	suz::IRenderDevice* renderDevice = GetScene()->GetRenderDevice();

	/* 加载Mesh */
	suz::Mesh* mesh = new suz::Mesh(vertices, indices, renderDevice);
	suz::MeshHandle meshHandle = meshManager.LoadMesh(mesh);
	
	/* 加载Material */
	suz::Material* material1 = new suz::Material(context, renderDevice);
	suz::MaterialHandle materialHandle1 = materialManager.LoadMaterial(material1);

	//std::filesystem::path filePath = suz::FileSystem::GetAssetsFolder() / "textures" / "1275469.jpg";
	suz::Material* material2 = new suz::Material(context, renderDevice);
	suz::MaterialHandle materialHandle2 = materialManager.LoadMaterial(material2);


	/*std::filesystem::path filePath = suz::FileSystem::GetAssetsFolder() / "model" / "pony_cartoon" / "scene.gltf";
	m_scene->LoadModel(filePath.string());*/

	/* 创建Actor */
	suz::Actor* actor1 = new suz::Actor("RootActor");
	m_scene->RegisterActor(actor1);

	suz::Actor* actor2 = new suz::Actor("ChildA");
	m_scene->RegisterActor(actor2, actor1);

	suz::Actor* actor3 = new suz::Actor("GrandChild");
	m_scene->RegisterActor(actor3, actor2);

	suz::Actor* light = new suz::Actor("DefaultLight");
	m_scene->RegisterActor(light);

	suz::MeshComponent* meshComponentActor1 = actor1->CreateDefaultSubComponent<suz::MeshComponent>();
	actor1->SetActorLocation({ 3.0f,0.0f,0.0f });
	meshComponentActor1->CreateMesh(meshHandle);
	meshComponentActor1->CreateMaterial(materialHandle1);

	suz::MeshComponent* meshComponentActor2 = actor2->CreateDefaultSubComponent<suz::MeshComponent>();
	actor2->SetActorWorldLocation({ 3.0f,1.2f,0.0f });
	actor2->SetActorRotation({ 0.0f,0.0f,0.0f });
	meshComponentActor2->CreateMesh(meshHandle);
	meshComponentActor2->CreateMaterial(materialHandle2);

	suz::MeshComponent* meshComponentActor3 = actor3->CreateDefaultSubComponent<suz::MeshComponent>();
	actor3->SetActorWorldLocation({ 3.0f,0.0f,1.5f });
	meshComponentActor3->CreateMesh(meshHandle);
	meshComponentActor3->CreateMaterial(materialHandle1);

	/* 添加点光源 */
	suz::LightComponent* lightComponent = light->CreateDefaultSubComponent<suz::LightComponent>("DefaultLight");

	/* 定义玩家Actor */
	suz::PlayerController* player = suz::PlayerController::CreateDefaultPlayerController(m_scene.get());
	m_scene->RegisterDefaultPlayer(player);

	suz::CameraComponent* camera = player->CreateDefaultSubComponent<suz::CameraComponent>();
	player->SetActorLocation({ 0.0f,0.0f,0.0f });
	player->SetActorRotation({ 0.0f,0.0f,0.0f });

	return true;
}

void SuzzaApplication::BeginPlay()
{
	m_scene->BeginPlay();
}

void SuzzaApplication::Update(float DeltaTime)
{
	m_scene->Update(DeltaTime);
}

void SuzzaApplication::Destroy()
{
	m_scene->Destroy();
}