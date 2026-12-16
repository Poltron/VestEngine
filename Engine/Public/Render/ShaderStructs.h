#pragma once

#include <cstdint>

#include "Core/Ensure.h"
#include "Render/GPUHandle.h"
#include "Render/Vertex.h"
#include "Render/Resources/TextureProxy.h"

#ifdef RENDER_VULKAN
typedef VkShaderModule CompiledShaderHandle;
#elif defined(RENDER_OPENGL)
typedef GLuint CompiledShaderHandle;
#endif

enum EShaderStageFlagBits : uint8_t
{
	VERTEX = 0x00,
	FRAGMENT = 0x01,
	//COMPUTE = 0x02
};

struct ShaderStageInfo
{
	EShaderStageFlagBits stage;
	CompiledShaderHandle module;
};
typedef uint8_t ShaderStageFlags;

enum class EShaderParameterType : uint8_t
{
	UINT,
	FLOAT,
	VEC3,
	VEC4,
	MAT4
};

struct ShaderParameter
{
	EShaderParameterType type;
	std::string name;
	uint32_t offset;
};

// todo: compute size/offsets automatically depending on datatype
struct ShaderParameters
{
	uint32_t size;
	std::vector<ShaderParameter> parameters;

	glm::vec4 getVec4(std::string_view inName, const uint8_t* inBuffer) const
	{
		uint32_t offset = getParameterOffset(inName);
		glm::vec4* parameterPtr = (glm::vec4*)(inBuffer + offset);
		return *parameterPtr;
	}

	uint32_t getUint(std::string_view inName, const uint8_t* inBuffer) const
	{
		uint32_t offset = getParameterOffset(inName);
		uint32_t* parameterPtr = (uint32_t*)(inBuffer + offset);
		return *parameterPtr;
	}

	uint32_t getParameterOffset(std::string_view inName) const
	{
		for (const ShaderParameter& parameter : parameters)
		{
			if (parameter.name == inName)
			{
				return parameter.offset;
			}
		}

		// note: parameter not found
		ensure(false);
		return UINT32_MAX;
	}
};

enum class EDataFormat : uint8_t
{
	R32G32B32A32,
	R32G32B32,
	R32G32,
	R32,
};

struct VertexInputAttribute
{
	EDataFormat format;
	uint32_t offset;

	VertexInputAttribute(EDataFormat inFormat, uint32_t inOffset)
		: format(inFormat), offset(inOffset)
	{ }
};

struct Shader
{
	std::string_view path;
	CompiledShaderHandle handle;

	std::vector<VertexInputAttribute> vertexInputs;
	uint32_t vertexSize;
	uint32_t parametersSize;
	std::vector<ShaderParameter> parameters;
	std::vector<ShaderParameter> pushConstants;
	uint32_t pushConstantsSize;

	EShaderStageFlagBits stage;
	bool bCameraBlock;
	bool bLightBlock;
	bool bTextures;
};