#version 450

#extension GL_ARB_separate_shader_objects : enable
#extension GL_EXT_nonuniform_qualifier : enable

struct IlluminateInfo
{
	vec3 lightLocation;
	float lightRadius;
	vec3 lightColor;
	float lightIntensity;

	/* 衰减参数 */
	float Kc;
	float Kl;
	float Kq;
	float pad;								// 内存对齐, 无意义
};


layout (push_constant) uniform ModelPush
{
	mat4 model;
	vec3 specularColor;
	float shininess;
	uint texSlot;
	float pad[3];
} modelData;

layout (set = 1, binding = 0) uniform IlluminateArrayInfo
{
	IlluminateInfo lights[16];
	uint lightCount;
} illuminateArray;

layout (set = 2, binding = 0) uniform sampler2D bindlessTextures[];

layout (location = 0) in vec3 worldPos;
layout (location = 1) in vec3 cameraLoc;
layout (location = 2) in vec3 fragNormal;
layout (location = 3) in vec2 fragTexCoord;

layout (location = 0) out vec4 outColor;

vec3 CalculateLight(IlluminateInfo Light, vec3 CameraLoc, vec3 WorldPos, vec3 Normal, vec3 SurfaceBase)
{
	vec3 LightVector = normalize(Light.lightLocation - WorldPos);				// 计算光源方向向量
	float distance = length(Light.lightLocation - WorldPos);

	/* 光源半径剔除 超出范围直接置0不计算 */
	if(distance > Light.lightRadius)
	{
		return vec3(0.0);
	}

	float diffuse = max(dot(Normal, LightVector), 0.0);
	 
	/* 距离衰减 */
	float attenuation = 1.0 / (Light.Kc + Light.Kl * distance + Light.Kq * distance * distance);
	/* 窗函数: 防止高光在光照范围外仍生效 */
	float window = Light.lightRadius > 0.0 ?
		clamp(1.0 - pow(distance / Light.lightRadius, 4.0), 0.0, 1.0) : 1.0;
	attenuation *= window * window;

	/* 计算最终漫反射结果 */
	/* 漫反射 * 物体基础颜色 * 光源颜色 * 光源亮度 * 光源衰减 */
	vec3 finalDiffuse = diffuse * SurfaceBase * Light.lightColor * Light.lightIntensity * attenuation;


	/* 高光计算模块 */
	vec3 ViewVector = normalize(CameraLoc - WorldPos);							// 计算摄像机方向向量

	float specFactor = 0.0;
	if(diffuse > 0.0)
	{
		vec3 HVector = normalize(LightVector + ViewVector);							// 计算半角向量
		specFactor = pow(max(dot(Normal, HVector), 0.0), max(modelData.shininess, 0.0));
	}

	vec3 specular = modelData.specularColor * specFactor * Light.lightColor * Light.lightIntensity * attenuation;

	return finalDiffuse + specular;
}

void main()
{
	vec3 Normal = normalize(fragNormal);							// 归一化法线向量

	/* 采样bindless纹理 物体基础颜色 */
	vec4 texColor = texture(bindlessTextures[nonuniformEXT(modelData.texSlot)], fragTexCoord);
	vec3 surfaceBase = texColor.rgb;

	vec3 totalDiffuse = vec3(0.0);									// 漫反射点积总和
	/* 遍历所有有效光源, 叠加漫反射 */
	for (uint i = 0; i < illuminateArray.lightCount; i++)
	{
		/* 将漫反射累加到总光照 */
		totalDiffuse += CalculateLight(illuminateArray.lights[i], cameraLoc, worldPos, Normal, surfaceBase);
	}

	/* 简单环境光 避免背光面完全漆黑 */
	vec3 ambient = 0.06f * surfaceBase;
	/* 光照结果 */
	vec3 finalRGB = ambient + totalDiffuse;

	outColor = vec4(finalRGB, texColor.a);
}