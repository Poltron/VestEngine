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
	VkShaderStageFlags getVkShaderStageFlags(ShaderStageFlags inShaderStageFlags);

	void extractShaderStructure(const std::vector<char>& inBytes, Shader& outShader);
	bool createVkShaderModule(VkDevice inDevice, const std::vector<char>& inCode, VkShaderModule& outShaderModule);
}