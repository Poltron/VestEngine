#pragma once

#include <cstdint>
#include <vulkan/vulkan.h>

class RHICommandRecorder;
class VulkanDevice;
class VulkanSwapchain;
struct VulkanFrame;

class VulkanCommandSubmitter
{
public:
	struct Config
	{
		RHICommandRecorder& recorder;
		VulkanDevice& device;
		VulkanSwapchain& swapchain;
		VulkanFrame& frame;
		uint32_t frameId;
		uint32_t imageId;
	};

	static bool executeCommands(Config& inConfig);
};

