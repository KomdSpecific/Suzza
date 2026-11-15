#pragma once

#include <glm/glm.hpp>

namespace suz
{
	struct ModelVertexData
	{
		glm::vec3 location;
		glm::vec3 color;
		glm::vec3 normal;
		glm::vec2 texCoord;
	};
}