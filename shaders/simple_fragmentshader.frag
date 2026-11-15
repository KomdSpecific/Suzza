#version 450

#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable

struct IlluminateInfo
{
	vec4 lightLocation;
	vec4 lightColor;
};


layout (set = 1, binding = 0) uniform IlluminateArrayInfo
{
	IlluminateInfo lights[16];
	uint lightCount;
} illuminateArray;

layout (set = 2, binding = 0) uniform sampler2D bindlessTextures[];

layout (location = 0) in vec3 worldPos;
layout (location = 1) in vec3 fragNormal;
layout (location = 2) in vec2 fragTexCoord;
layout (location = 3) flat in uint textureSlot;

layout (location = 0) out vec4 outColor;

void main()
{
	vec3 NVector = normalize(fragNormal);							// 归一化法线向量

	/* 采样bindless纹理 物体基础颜色 */
	vec4 texColor = texture(bindlessTextures[nonuniformEXT(textureSlot)], fragTexCoord);
	vec3 surfaceBase = texColor.rgb;

	vec3 totalDiffuse = vec3(0.0);									// 漫反射点积总和
	/* 遍历所有有效光源, 叠加漫反射 */
	for (uint i = 0; i < illuminateArray.lightCount; i++)
	{
		vec3 lightPos = illuminateArray.lights[i].lightLocation.xyz;
		vec3 LVector = normalize(lightPos - worldPos);				// 计算光源方向向量

		float diff = max(dot(NVector, LVector), 0.0);
		/* 漫反射 = 点积 * 光源颜色, 累加到总光照 */
		totalDiffuse += diff * illuminateArray.lights[i].lightColor.rgb;
	}

	/* 简单环境光 避免背光面完全漆黑 */
	vec3 ambient = 0.06f * surfaceBase;
	/* 光照结果 * 物体纹理颜色 */
	vec3 finalRGB = (ambient + totalDiffuse) * surfaceBase;

	outColor = vec4(finalRGB, texColor.a);
}