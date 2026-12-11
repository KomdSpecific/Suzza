#include "Mesh.h"
#include "RenderDevice.h"
//#include "RenderContext.h"
//#include "BufferContext.h"
//#include "VulkanResourceManager.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	Mesh::Mesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice)
	{
		MeshDesc desc = CreateMeshDesc(Vertices, Indices);
		//BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();

		//VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		/*bufferContext->CreateVertexBuffer(Vertices.data(), vertexSize, m_vertexBuffer, m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), m_indexBuffer, m_indexBufferMemory);

		m_indexBufferSize = static_cast<uint32>(Indices.size());
		m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();*/
		m_renderDevice = RenderDevice;
		m_meshHandle = RenderDevice->CreateMesh(desc);
	}

	Mesh::Mesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice)
	{
		Vector<Vertex> vertices{};
		vertices.resize(Vertices.size());
		memcpy(vertices.data(), Vertices.data(), sizeof(ModelVertexData) * Vertices.size());

		MeshDesc desc = CreateMeshDesc(vertices, Indices);

		/*BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();

		VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		bufferContext->CreateVertexBuffer(vertices.data(), vertexSize, m_vertexBuffer, m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), m_indexBuffer, m_indexBufferMemory);

		m_indexBufferSize = static_cast<uint32>(Indices.size());
		m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();*/
		m_renderDevice = RenderDevice;
		m_meshHandle = RenderDevice->CreateMesh(desc);
	}

	Mesh::~Mesh()
	{
		if (m_isAlive)
		{
			SUZZA_LOG_ERROR("Class Mesh Warning: 未调用Destroy手动销毁!");
			Destroy();
		}
	}

	Mesh* Mesh::CreateMesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice)
	{
		Mesh* mesh = new Mesh();

		MeshDesc desc = CreateMeshDesc(Vertices, Indices);

		mesh->m_renderDevice = RenderDevice;
		mesh->m_meshHandle = RenderDevice->CreateMesh(desc);
		/*BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();
		
		VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		bufferContext->CreateVertexBuffer(Vertices.data(), vertexSize, mesh->m_vertexBuffer, mesh->m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), mesh->m_indexBuffer, mesh->m_indexBufferMemory);

		mesh->m_indexBufferSize = static_cast<uint32>(Indices.size());
		mesh->m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();*/

		return mesh;
	}

	Mesh* Mesh::CreateMesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice)
	{
		Vector<Vertex> vertices(Vertices.size());
		memcpy(vertices.data(), Vertices.data(), sizeof(Vertex) * Vertices.size());

		Mesh* mesh = new Mesh();

		MeshDesc desc = CreateMeshDesc(vertices, Indices);

		mesh->m_renderDevice = RenderDevice;
		mesh->m_meshHandle = RenderDevice->CreateMesh(desc);

		return mesh;

		/*BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();

		VkDeviceSize vertexSize = sizeof(Vertex) * vertices.size();
		bufferContext->CreateVertexBuffer(vertices.data(), vertexSize, mesh->m_vertexBuffer, mesh->m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), mesh->m_indexBuffer, mesh->m_indexBufferMemory);

		mesh->m_indexBufferSize = static_cast<uint32>(Indices.size());
		mesh->m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();*/
	}

	void Mesh::Destroy()
	{
		/*if (m_device == VK_NULL_HANDLE)
		{
			SUZZA_LOG_ERROR("Mesh销毁失败, 逻辑设备m_device不合法!");
			return;
		}

		vkDestroyBuffer(m_device, m_vertexBuffer, nullptr);
		vkFreeMemory(m_device, m_vertexBufferMemory, nullptr);

		vkDestroyBuffer(m_device, m_indexBuffer, nullptr);
		vkFreeMemory(m_device, m_indexBufferMemory, nullptr);*/
		if (!m_isAlive) return;

		if (m_renderDevice && m_meshHandle.IsValid())
		{
			m_renderDevice->DestroyMesh(m_meshHandle);
			m_meshHandle = RhiMeshHandle();
		}
		m_renderDevice = nullptr;

		m_isAlive = false;
	}

	MeshDesc Mesh::CreateMeshDesc(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices)
	{
		MeshDesc desc{};
		desc.vertexData = Vertices.data();
		desc.vertexStride = sizeof(Vertex);
		desc.vertexCount = static_cast<uint32>(Vertices.size());

		desc.indexData = Indices.data();
		desc.indexCount = static_cast<uint32>(Indices.size());

		return desc;
	}
}