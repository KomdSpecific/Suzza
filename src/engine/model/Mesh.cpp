#include "Mesh.h"
#include "Engine.h"
#include "VulkanResourceManager.h"

#include "debug/SuzzaLog.h"

namespace suz
{
	Mesh::Mesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices)
	{
		BufferContext* bufferContext = Engine::GetVulkanResourceManager().GetBufferContext();

		VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		bufferContext->CreateVertexBuffer(Vertices.data(), vertexSize, m_vertexBuffer, m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), m_indexBuffer, m_indexBufferMemory);

		m_indexBufferSize = static_cast<uint32>(Indices.size());
	}

	Mesh::Mesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices)
	{
		Vector<Vertex> vertices{};
		vertices.resize(Vertices.size());
		memcpy(vertices.data(), Vertices.data(), sizeof(ModelVertexData) * Vertices.size());

		BufferContext* bufferContext = Engine::GetVulkanResourceManager().GetBufferContext();

		VkDeviceSize vertexSize = sizeof(Vertex) * Vertices.size();
		bufferContext->CreateVertexBuffer(vertices.data(), vertexSize, m_vertexBuffer, m_vertexBufferMemory);
		bufferContext->CreateIndexBuffer(Indices.data(), Indices.size(), m_indexBuffer, m_indexBufferMemory);

		m_indexBufferSize = static_cast<uint32>(Indices.size());
	}

	Mesh::~Mesh()
	{
		if (*m_isAlive)
		{
			SUZZA_LOG_ERROR("Class Mesh Warning: 未调用Destroy手动销毁!");
			Destroy();
		}
	}

	void Mesh::Destroy()
	{
		if (!(*m_isAlive)) return;

		VkDevice device = Engine::GetVulkanResourceManager().GetDevice()->GetDevice();
		vkDestroyBuffer(device, m_vertexBuffer, nullptr);
		vkFreeMemory(device, m_vertexBufferMemory, nullptr);

		vkDestroyBuffer(device, m_indexBuffer, nullptr);
		vkFreeMemory(device, m_indexBufferMemory, nullptr);

		*m_isAlive = false;
	}
}