#version 450
#extension GL_ARB_separate_shader_objects : enable

layout (push_constant) uniform ModelPush
{
	mat4 model;
	uint texSlot;
} modelData;

layout (set = 0, binding = 0) uniform CameraViewportInfo
{
	vec4 cameraLocation;
	mat4 view;
	mat4 projection;
} cameraViewport;

layout (location = 0) in vec3 position;
layout (location = 1) in vec3 color;
layout (location = 2) in vec3 normal;
layout (location = 3) in vec2 texCoord;

layout (location = 0) out vec3 worldPos;
layout (location = 1) out vec3 cameraLoc;
layout (location = 2) out vec3 fragNormal;
layout (location = 3) out vec2 fragTexCoord;
layout (location = 4) flat out uint textureSlot;

void main()
{
	vec4 wPos = modelData.model * vec4(position, 1.0);

	worldPos = wPos.xyz;
	cameraLoc = cameraViewport.cameraLocation.xyz;
	fragNormal = mat3(transpose(inverse(modelData.model))) * normal;
	fragTexCoord = texCoord;
	textureSlot = modelData.texSlot;
	
	gl_Position = cameraViewport.projection * cameraViewport.view * wPos;
}