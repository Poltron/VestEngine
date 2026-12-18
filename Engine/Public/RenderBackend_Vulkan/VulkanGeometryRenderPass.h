#pragma once

#include <vulkan/vulkan.h>

#include "Render/GPUHandle.h"

class VulkanDevice;
class VulkanImage;
class VulkanSwapchain;

class VulkanGeometryRenderPass
{
	VkDevice device;

	VkRenderPass renderPass;
	std::vector<VkFramebuffer> framebuffers;
	GPUAllocHandle depthBufferHandle = GPUAllocHandle::invalid;

public:
	VkRenderPass getRenderPass() const { return renderPass; }
	const std::vector<VkFramebuffer>& getFramebuffers() const { return framebuffers; }

	bool initialize(VulkanDevice& inDevice, const VulkanSwapchain& inSwapchain);
	void free(VulkanDevice& inDevice);

private:
	bool createFramebuffers(VulkanDevice& inDevice, const VulkanSwapchain& inSwapchain);
	bool createDepthResources(VulkanDevice& inDevice, const VkExtent2D& inExtent);

	bool findSupportedFormat(VkPhysicalDevice inPhysicalDevice, const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features, VkFormat& outFormat);
	bool findDepthFormat(VkPhysicalDevice inPhysicalDevice, VkFormat& outFormat);
};