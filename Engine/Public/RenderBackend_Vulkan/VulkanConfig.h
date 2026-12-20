#pragma once

#include "RenderBackend/RenderConfig.h"

namespace vulkanConfig
{
	constexpr size_t frameBufferSize = 5 * MB;
	constexpr uint32_t materialBufferSize = 5 * MB;
	constexpr uint8_t imageArraySize = 16;
	
	constexpr uint32_t maxUniformBufferDescriptorSet = 4;
	constexpr uint32_t maxSamplerDescriptorSet = 1;
	constexpr uint32_t maxImageDescriptorSet = 16;
}

enum class EDescriptorSet : uint8_t
{
	FRAME = 0,
	TEXTURE,
	MATERIAL,
	MAX
};