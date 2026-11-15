#pragma once

#include "SuzzaTypes.h"

#include <glm/mat4x4.hpp>

namespace suz
{
	struct ModelConstant
	{
		glm::mat4 modelMatrix;
		uint32 slotIndex;
	};

	static_assert(sizeof(ModelConstant) == 68, "ModelConstant布局与vertexShader.vert布局不一致!");
	static_assert(offsetof(ModelConstant, ModelConstant::slotIndex) == 64, "slotIndex必须位于ModelConstant的偏移量64处!");


	struct CameraViewportInfo
	{
		glm::mat4 viewMatrix;
		glm::mat4 projectionMatrix;
	};

	static_assert(sizeof(CameraViewportInfo) == 128, "CameraViewportInfo的布局与vertexShader.vert的 uniform 不一致!");

	struct IlluminateInfo
	{
		glm::vec4 lightLocation;
		glm::vec4 lightColor;
	};

	static_assert(offsetof(IlluminateInfo, IlluminateInfo::lightColor) == 16, "lightColor必须位于IlluminateInfo的偏移量64处!");
	static_assert(sizeof(IlluminateInfo) % 16 == 0, "IlluminateInfo的内存占用必须为16的倍数!");

	/* 最大支持光源数量 */
#define MAX_LIGHT_NUM 16

	struct IlluminateArrayInfo
	{
		IlluminateInfo lights[MAX_LIGHT_NUM];
		uint32 lightCount = 0;
		glm::vec3 pad;							// 作用: 内存对齐, 无意义
	};
}