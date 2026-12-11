#pragma once

#include "SuzzaTypes.h"
#include "RhiResource.h"
#include "Vertex.h"

namespace suz
{
	struct RenderContext;

	class IRenderDevice;

	class Mesh
	{
	public:
		Mesh() = default;
		Mesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice);
		Mesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice);
		~Mesh();

		static Mesh* CreateMesh(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice);
		static Mesh* CreateMesh(const Vector<ModelVertexData>& Vertices, const Vector<uint32>& Indices, IRenderDevice* RenderDevice);

		void Destroy();

	private:
		static MeshDesc CreateMeshDesc(const Vector<Vertex>& Vertices, const Vector<uint32>& Indices);

		IRenderDevice* m_renderDevice = nullptr;
		RhiMeshHandle m_meshHandle = {};

		bool m_isAlive = true;

	public:
		inline const RhiMeshHandle& GetRhiMeshHandle() const { return m_meshHandle; }
		/*VkDevice m_device = {};

		VkBuffer m_vertexBuffer = {};
		VkDeviceMemory m_vertexBufferMemory = {};

		VkBuffer m_indexBuffer = {};
		VkDeviceMemory m_indexBufferMemory = {};
		uint32 m_indexBufferSize = 0;

	public:
		inline VkBuffer& GetMeshVertexBuffer() { return m_vertexBuffer; }
		inline VkBuffer& GetMeshIndexBuffer() { return m_indexBuffer; }
		inline const uint32& GetIndexBufferSize() const { return m_indexBufferSize; }*/
	};
}