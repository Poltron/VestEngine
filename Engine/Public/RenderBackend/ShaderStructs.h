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

enum EShaderStageFlagBits : uint8_t
{
	VERTEX = 0x00,
	FRAGMENT = 0x01,
	//COMPUTE = 0x02
};

typedef uint8_t ShaderStageFlags;

enum class EShaderBlockType : uint8_t
{
	CAMERA = 0,
	LIGHT,
	TEXTURE,
	SAMPLER,
	MAX
};

struct ShaderBlock
{
	uint32_t set = UINT32_MAX;
	uint32_t binding;
	EShaderBlockType shaderBlockType; // it stored in fixed sized array, with fixed index based on enum, useless
	ShaderStageFlags stage;
	EDescriptorType type;

	bool isValid() const
	{
		return set != UINT32_MAX;
	}
};

using ShaderBlocks = std::array<ShaderBlock, (uint8_t)EShaderBlockType::MAX>;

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
	// todo: remove path ? having it be a string_view is risky, where does it point ?
	std::string_view path;
	CompiledShaderHandle handle;

	std::vector<VertexInputAttribute> vertexInputAttributes;
	ShaderBlocks shaderBlocks;
	std::vector<ShaderParameter> materialBindings;
	std::vector<ShaderParameter> pushConstants;
	uint32_t vertexInputSize;
	uint32_t bindingsSize;
	uint32_t pushConstantsSize;

	EShaderStageFlagBits stage;
};