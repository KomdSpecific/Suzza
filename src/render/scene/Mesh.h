#pragma once

#include "SuzzaTypes.h"
#include "Vertex.h"

#include <vulkan/vulkan.h>

namespace suz
{
	struct RenderContext;

	class Mesh
	{
	public:
		Mesh() = default;
		Mesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, RenderContext& Context);
		Mesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, RenderContext& Context);
		~Mesh();

		static Mesh* CreateMesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, RenderContext& Context);
		static Mesh* CreateMesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, RenderContext& Context);

		void Destroy();

	private:
		VkDevice m_device = {};

		VkBuffer m_vertexBuffer = {};
		VkDeviceMemory m_vertexBufferMemory = {};

		VkBuffer m_indexBuffer = {};
		VkDeviceMemory m_indexBufferMemory = {};
		uint32 m_indexBufferSize = 0;

	public:
		inline VkBuffer& GetMeshVertexBuffer() { return m_vertexBuffer; }
		inline VkBuffer& GetMeshIndexBuffer() { return m_indexBuffer; }
		inline const uint32& GetIndexBufferSize() const { return m_indexBufferSize; }
	};
}