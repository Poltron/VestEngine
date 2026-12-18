#pragma once

#include <vulkan/vulkan.h>

#include "Render/PipelineDesc.h"
#include "RenderBackend_Vulkan/VulkanShaderHelper.h"

class VulkanDevice;

struct ShaderProgram
{
	std::array<uint32_t, MAXSHADERSCOUNT> shaders;
	std::array<VkDescriptorSetLayout, 3> layouts;
	std::array<VkPushConstantRange, MAXSHADERSCOUNT> pushConstantRanges;
};

class VulkanPipeline
{
	VkDevice device;

	VkPipeline pipeline;
	VkPipelineLayout pipelineLayout;

	size_t hash;

public:
	VkPipeline getPipeline() const { return pipeline; }
	VkPipelineLayout getPipelineLayout() const { return pipelineLayout; }
	size_t getHash() const { return hash; }

	VulkanPipeline() = delete;
	VulkanPipeline(VkDevice inDevice
		, const std::vector<VkDescriptorSetLayout>& inDescriptorSetLayouts
		, const std::vector<VkPushConstantRange>& inPushConstantRanges
		, const std::vector<VkShaderModule>& inShaderModules
		, const std::vector<VertexInputAttribute>& inVertexInputAttributes
		, VkExtent2D inSwapchainExtent
		, EPrimitiveTopology inTopology
		, RasterizationState inRasterization
		, VkRenderPass inRenderPass);
	~VulkanPipeline();

private:
	bool createPipelineLayout(const std::vector<VkDescriptorSetLayout>& inDescriptorSetLayouts
		, const std::vector<VkPushConstantRange>& inPushConstantRanges
		, VkPipelineLayout& outPipelineLayout);
	bool createPipeline(const std::vector<VkShaderModule>& inShaderModules
		, const std::vector<VertexInputAttribute>& inVertexInputAttributes
		, VkExtent2D inSwapchainExtent
		, EPrimitiveTopology inTopology
		, RasterizationState inRasterization
		, VkRenderPass inRenderPass
		, VkPipeline& outPipeline);
};