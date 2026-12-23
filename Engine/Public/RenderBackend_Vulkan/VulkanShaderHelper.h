#pragma once

#include <vulkan/vulkan.h>
#include "RenderBackend/PipelineDesc.h"
#include "RenderBackend/ShaderStructs.h"

namespace shader
{
	VkShaderStageFlags getVkShaderStageFlags(EShaderStage inShaderStage);
	VkShaderStageFlags getVkShaderStageFlags(ShaderStageFlags inShaderStageFlags);

	void extractShaderStructure(const std::vector<char>& inBytes, Shader& outShader);
	bool createVkShaderModule(VkDevice inDevice, const std::vector<char>& inCode, VkShaderModule& outShaderModule);
}