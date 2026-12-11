#include "VulkanVertexInput.h"
#include "Vertex.h"

namespace suz
{
	VkVertexInputBindingDescription CreateBindingDescription()
	{
		VkVertexInputBindingDescription bindingDescription{};
		bindingDescription.binding = 0;									// 顶点数组中开始绑定的位置(索引)
		bindingDescription.stride = Vertex::stride;						// 每个顶点所有属性的总字节
		bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;		// 每个顶点之后移动到下一个实例条目

		return bindingDescription;
	}

	Vector<VkVertexInputAttributeDescription> CreateAttributeDescription()
	{
		Vector<VkVertexInputAttributeDescription> attributeDescriptions(4);
		attributeDescriptions[0].location = 0;							// 对应着色器的location指令
		attributeDescriptions[0].binding = 0;							// 顶点数组中开始绑定的位置(索引)
		attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;	// 描述属性的所有分量, 此处3个32位浮点分量
		attributeDescriptions[0].offset = offsetof(ModelVertexData, location);	// 从顶点内开始读取的偏移量

		attributeDescriptions[1].location = 1;
		attributeDescriptions[1].binding = 0;
		attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
		attributeDescriptions[1].offset = offsetof(ModelVertexData, color);

		attributeDescriptions[2].location = 2;
		attributeDescriptions[2].binding = 0;
		attributeDescriptions[2].format = VK_FORMAT_R32G32B32_SFLOAT;
		attributeDescriptions[2].offset = offsetof(ModelVertexData, normal);

		attributeDescriptions[3].location = 3;
		attributeDescriptions[3].binding = 0;
		attributeDescriptions[3].format = VK_FORMAT_R32G32_SFLOAT;
		attributeDescriptions[3].offset = offsetof(ModelVertexData, texCoord);

		return attributeDescriptions;
	}
}