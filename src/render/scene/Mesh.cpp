#include "Mesh.h"
#include "RenderContext.h"
#include "BufferContext.h"
#include "VulkanResourceManager.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	Mesh::Mesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, RenderContext& Context)
	{
		BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();

		VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		bufferContext->CreateVertexBuffer(Vertices.data(), vertexSize, m_vertexBuffer, m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), m_indexBuffer, m_indexBufferMemory);

		m_indexBufferSize = static_cast<uint32>(Indices.size());
		m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();
	}

	Mesh::Mesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, RenderContext& Context)
	{
		Vector<Vertex> vertices{};
		vertices.resize(Vertices.size());
		memcpy(vertices.data(), Vertices.data(), sizeof(ModelVertexData) * Vertices.size());

		BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();

		VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		bufferContext->CreateVertexBuffer(vertices.data(), vertexSize, m_vertexBuffer, m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), m_indexBuffer, m_indexBufferMemory);

		m_indexBufferSize = static_cast<uint32>(Indices.size());
		m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();
	}

	Mesh::~Mesh()
	{
	}

	Mesh* Mesh::CreateMesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, RenderContext& Context)
	{
		Mesh* mesh = new Mesh();

		BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();
		
		VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		bufferContext->CreateVertexBuffer(Vertices.data(), vertexSize, mesh->m_vertexBuffer, mesh->m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), mesh->m_indexBuffer, mesh->m_indexBufferMemory);

		mesh->m_indexBufferSize = static_cast<uint32>(Indices.size());
		mesh->m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();

		return mesh;
	}

	Mesh* Mesh::CreateMesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, RenderContext& Context)
	{
		Vector<Vertex> vertices(Vertices.size());
		memcpy(vertices.data(), Vertices.data(), sizeof(Vertex) * Vertices.size());

		Mesh* mesh = new Mesh();

		BufferContext* bufferContext = Context.vulkanResourceManager->GetBufferContext();

		VkDeviceSize vertexSize = sizeof(Vertex) * vertices.size();
		bufferContext->CreateVertexBuffer(vertices.data(), vertexSize, mesh->m_vertexBuffer, mesh->m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), mesh->m_indexBuffer, mesh->m_indexBufferMemory);

		mesh->m_indexBufferSize = static_cast<uint32>(Indices.size());
		mesh->m_device = Context.vulkanResourceManager->GetDevice()->GetDevice();

		return mesh;
	}

	void Mesh::Destroy()
	{
		if (m_device == VK_NULL_HANDLE)
		{
			SUZZA_LOG_ERROR("Mesh销毁失败, 逻辑设备m_device不合法!");
			return;
		}

		vkDestroyBuffer(m_device, m_vertexBuffer, nullptr);
		vkFreeMemory(m_device, m_vertexBufferMemory, nullptr);

		vkDestroyBuffer(m_device, m_indexBuffer, nullptr);
		vkFreeMemory(m_device, m_indexBufferMemory, nullptr);
	}
}