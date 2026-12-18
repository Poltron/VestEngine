#pragma once

#define KB 1024
#define MB (KB * KB)
#define FRAME_COUNT 2

namespace renderConfig
{
	static constexpr size_t getFrameBufferSize() { return 5 * MB; }
	static constexpr uint32_t getMaterialBufferSize() { return 5 * MB; }
	static constexpr uint8_t getImageArraySize() { return 16; }

	static constexpr uint32_t getMaxUniformBufferDescriptorSet() { return 4; }
	static constexpr uint32_t getMaxSamplerDescriptorSet() { return 1; }
	static constexpr uint32_t getMaxImageDescriptorSet() { return 16; }
}