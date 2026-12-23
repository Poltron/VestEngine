#pragma once

#include <array>
#include <cstdint>

#include "Core/Ensure.h"
#include "Render/BindGroupConfig.h"
#include "Render/GPUHandle.h"
#include "Render/MaterialConfig.h"
#include "Render/TextureConfig.h"
#include "Render/Vertex.h"
#include "RenderBackend/RenderBackendDef.h"

enum class EShaderStage : uint8_t
{
	VERTEX = 0,
	FRAGMENT = 1,
	MAX = 2
};

enum EShaderStageFlagBits : uint8_t
{
	VERTEX = 0x01,
	FRAGMENT = 0x02,
	//COMPUTE = 0x04
};

typedef uint8_t ShaderStageFlags;

enum class EShaderSetBinding : uint8_t
{
	CAMERA = 0,
	LIGHT,
	TEXTURE,
	SAMPLER,
	MATERIAL,
	MAX
};

struct ShaderSetBinding
{
	uint32_t set = UINT32_MAX;
	uint32_t binding;
	EShaderSetBinding type;
	ShaderStageFlags stage;
	EDescriptorType descriptorType;
	uint32_t descriptorCount;

	bool isValid() const
	{
		return set != UINT32_MAX;
	}
};

using ShaderSetBindings = std::array<ShaderSetBinding, (uint8_t)EShaderSetBinding::MAX>;

struct VertexInputAttribute
{
	EDataFormat format;
	uint32_t offset;

	VertexInputAttribute(EDataFormat inFormat, uint32_t inOffset)
		: format(inFormat), offset(inOffset)
	{ }
};

#ifdef RENDER_VULKAN
typedef VkShaderModule CompiledShaderHandle;
#elif defined(RENDER_OPENGL)
typedef GLuint CompiledShaderHandle;
#endif

struct Shader
{
	std::string path;
	CompiledShaderHandle handle;

	std::vector<VertexInputAttribute> vertexInputAttributes;
	ShaderSetBindings shaderSetBindings;
	std::vector<ShaderParameter> materialBindings;
	std::vector<ShaderParameter> pushConstants;
	uint32_t vertexInputSize;
	uint32_t materialBindingsSize;
	uint32_t pushConstantsSize;

	EShaderStage stage;
};