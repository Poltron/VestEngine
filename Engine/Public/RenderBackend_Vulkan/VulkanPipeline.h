#pragma once

#include <array>
#include <vulkan/vulkan.h>

#include "RenderBackend/PipelineDesc.h"
#include "RenderBackend_Vulkan/VulkanConfig.h"
#include "RenderBackend_Vulkan/VulkanShaderHelper.h"

class VulkanDevice;

struct ShaderProgram
{
	using ShaderSet = std::array<uint32_t, (uint8_t)EShaderStage::MAX>;
	using SetLayouts = std::array<uint32_t, (uint8_t)EDescriptorSet::MAX>;
	using PushConstants = std::array<VkPushConstantRange, (uint8_t)EShaderStage::MAX>;

	std::vector<VertexInputAttribute> vertexInputs;
	
	ShaderSetBindings shaderSetBindings;
	std::vector<ShaderParameter> materialBindings;
	std::vector<ShaderParameter> pushConstants;

	uint32_t fixedBlocksSize;
	uint32_t materialBindingsSize;
	uint32_t pushConstantsSize;

	ShaderSet shaders;
	SetLayouts layouts;
	PushConstants pushConstantRanges;

	std::array<uint32_t, FRAME_COUNT> frameDescriptorSetHandles;
	uint32_t textureDescriptorSetHandle;
	uint32_t materialDescriptorSetHandle;

	bool equals(const ShaderSet& inOtherShaders) const
	{
		for (uint32_t i = 0; i < shaders.size(); ++i)
		{
			if (shaders[i] != inOtherShaders[i])
			{
				return false;
			}
		}
		return true;
	}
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
		, VkPipelineLayout inLayout
		, EPrimitiveTopology inTopology
		, RasterizationState inRasterization
		, VkRenderPass inRenderPass
		, const std::vector<VkShaderModule>& inShaderModules
		, const std::vector<VertexInputAttribute>& inVertexInputAttributes);
	~VulkanPipeline();

	static bool createPipelineLayout(VkDevice inDevice
		, const std::vector<VkDescriptorSetLayout>& inDescriptorSetLayouts
		, const ShaderProgram::PushConstants& inPushConstantRanges
		, VkPipelineLayout& outPipelineLayout);

private:
	bool createPipeline(const std::vector<VkShaderModule>& inShaderModules
		, const std::vector<VertexInputAttribute>& inVertexInputAttributes
		, EPrimitiveTopology inTopology
		, RasterizationState inRasterization
		, VkRenderPass inRenderPass
		, VkPipeline& outPipeline);
};