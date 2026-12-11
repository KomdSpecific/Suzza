#pragma once

#include "SuzzaTypes.h"
#include "structtype/ModelStructor.h"

namespace suz
{
	struct Vertex : public ModelVertexData
	{
		static constexpr uint32 stride = sizeof(ModelVertexData);
		using ModelVertexData::ModelVertexData;

		Vertex() = default;
		Vertex(const ModelVertexData& Data) : ModelVertexData(Data) {}
	};
}