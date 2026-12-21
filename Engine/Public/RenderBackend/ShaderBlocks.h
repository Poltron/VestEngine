#pragma once

#include <functional>

#include "Core/Ensure.h"
#include "Render/Resources/TextureProxy.h"

struct alignas(16) CameraBlockData
{
	glm::mat4 view;
	glm::mat4 proj;
};

struct AmbientLight
{
	glm::vec3 color; // 12
	float intensity; // 16
};

struct DirectionalLight
{
	glm::vec3 color; // 12
	glm::vec3 forward; // 24
	float intensity; // 28
};

struct alignas(16) PointLight
{
	glm::vec3 color; // 12
	glm::vec3 position; // 24
	float intensity; // 28
	float constant; // 32
	float linear; // 34
	float quadratic; // 38

	char padding[10]; // 48
};

struct alignas(16) LightBlockData
{
	AmbientLight ambient;
	DirectionalLight directional;
	PointLight points[4];
	uint32_t pointLightCount;
	glm::vec3 viewPosition;
};

struct alignas(128) TextureData
{
	TextureView textures[16];
};

struct alignas(16) InstanceData
{
	glm::mat4 model;
};