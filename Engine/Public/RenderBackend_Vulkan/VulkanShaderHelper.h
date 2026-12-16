#pragma once

#include <vulkan/vulkan.h>
#include "Render/PipelineDesc.h"
#include "Render/ShaderStructs.h"

struct VkShaderStageInfo
{
	EShaderStageFlagBits stage;
	VkShaderModule module;
};

namespace shader
{
	VkPrimitiveTopology getVkPrimitiveTopology(EPrimitiveTopology inTopology);
	VkShaderStageFlags getVkShaderStageFlags(ShaderStageFlags inShaderStageFlags);

	void extractShaderParameters(const std::vector<char>& inBytes, Shader& outShaderParameters);
	bool createVkShaderModule(VkDevice inDevice, const std::vector<char>& inCode, VkShaderModule& outShaderModule);
}