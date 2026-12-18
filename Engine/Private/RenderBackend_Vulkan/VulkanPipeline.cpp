#include "RenderBackend_Vulkan/VulkanPipeline.h"

#include <array>
#include <vector>

#include "Core/Ensure.h"

#include "RenderBackend_Vulkan/VulkanDevice.h"

namespace
{
	VkVertexInputBindingDescription createVkVertexInputBindingDescription(uint32_t inBinding, uint32_t inStride)
	{
		VkVertexInputBindingDescription bindingDescription{};
		bindingDescription.binding = inBinding;
		bindingDescription.stride = inStride;
		bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
		return bindingDescription;
	}

	VkPolygonMode getVkPolygonMode(EPolygonMode inPolygonMode)
	{
		switch (inPolygonMode)
		{
		case EPolygonMode::POINT:
			return VkPolygonMode::VK_POLYGON_MODE_POINT;
		case EPolygonMode::LINE:
			return VkPolygonMode::VK_POLYGON_MODE_LINE;
		case EPolygonMode::FILL:
			return VkPolygonMode::VK_POLYGON_MODE_FILL;
		}
		
		assert(false);
		return VkPolygonMode::VK_POLYGON_MODE_MAX_ENUM;
	}

	VkFrontFace getVkFrontFace(EFrontFace inFrontFace)
	{
		switch (inFrontFace)
		{
		case EFrontFace::COUNTER_CLOCKWISE:
			return VkFrontFace::VK_FRONT_FACE_COUNTER_CLOCKWISE;
		case EFrontFace::CLOCKWISE:
			return VkFrontFace::VK_FRONT_FACE_CLOCKWISE;
		}

		assert(false);
		return VkFrontFace::VK_FRONT_FACE_MAX_ENUM;
	}

	VkCullModeFlagBits getVkCullingMode(ECullingMode inCullingMode)
	{
		switch (inCullingMode)
		{
		case ECullingMode::FRONT:
			return VkCullModeFlagBits::VK_CULL_MODE_FRONT_BIT;
		case ECullingMode::BACK:
			return VkCullModeFlagBits::VK_CULL_MODE_BACK_BIT;
		case ECullingMode::FRONT_AND_BACK:
			return VkCullModeFlagBits::VK_CULL_MODE_FRONT_AND_BACK;
		}

		assert(false);
		return VkCullModeFlagBits::VK_CULL_MODE_FLAG_BITS_MAX_ENUM;
	}

	VkPrimitiveTopology getVkPrimitiveTopology(EPrimitiveTopology inTopology)
	{
		switch (inTopology)
		{
		case EPrimitiveTopology::POINT_LIST:
			return VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_POINT_LIST;
		case EPrimitiveTopology::LINE_LIST:
			return VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
		case EPrimitiveTopology::TRIANGLE_LIST:
			return VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
		}
		assert(false);
		return VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_MAX_ENUM;
	}

	VkFormat getVkFormat(EDataFormat inFormat)
	{
		switch (inFormat)
		{
			case EDataFormat::R32G32B32A32:
				return VK_FORMAT_R32G32B32A32_SFLOAT;
				break;
			case EDataFormat::R32G32B32:
				return VK_FORMAT_R32G32B32_SFLOAT;
				break;
			case EDataFormat::R32G32:
				return VK_FORMAT_R32G32_SFLOAT;
				break;
			case EDataFormat::R32:
				return VK_FORMAT_R32_SFLOAT;
				break;
		}

		ensure(false);
		return VkFormat::VK_FORMAT_UNDEFINED;
	}

	uint32_t getFormatSize(EDataFormat inFormat)
	{
		switch (inFormat)
		{
			case EDataFormat::R32G32B32A32:
				return sizeof(glm::vec4);
			case EDataFormat::R32G32B32:
				return sizeof(glm::vec3);
			case EDataFormat::R32G32:
				return sizeof(glm::vec2);
			case EDataFormat::R32:
				return sizeof(float);
		}
		ensure(false);
		return 0;
	}

	void createVkInputAttributeDescriptions(const std::vector<VertexInputAttribute>& inVertexInputAttributes, uint32_t inBinding, std::vector<VkVertexInputAttributeDescription>& outVkVertexInputAttributes, uint32_t& outVertexInputSize)
	{
		outVkVertexInputAttributes.clear();
		for (uint32_t i = 0; i < inVertexInputAttributes.size(); ++i)
		{
			outVertexInputSize += getFormatSize(inVertexInputAttributes[i].format);

			VkVertexInputAttributeDescription vkElement{};
			vkElement.binding = inBinding;
			vkElement.location = i;
			vkElement.format = getVkFormat(inVertexInputAttributes[i].format);
			vkElement.offset = inVertexInputAttributes[i].offset;
			outVkVertexInputAttributes.push_back(vkElement);
		}
	}

	void createVkPipelineShaderStageCreateInfos(const std::vector<VkShaderModule>& inShaderModules, std::vector<VkPipelineShaderStageCreateInfo>& outVkPipelineShaderStageCreateInfos)
	{
		outVkPipelineShaderStageCreateInfos.clear();
		outVkPipelineShaderStageCreateInfos.reserve(inShaderModules.size());

		for (uint32_t i = 0; i < inShaderModules.size(); ++i)
		{
			VkPipelineShaderStageCreateInfo info{};
			info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
			info.stage = (VkShaderStageFlagBits)shader::getVkShaderStageFlags((EShaderStageFlagBits)i);
			info.module = inShaderModules[i];
			info.pName = "main";
			outVkPipelineShaderStageCreateInfos.push_back(info);
		}
	}
}

VulkanPipeline::VulkanPipeline(VkDevice inDevice
	, const std::vector<VkDescriptorSetLayout>& inDescriptorSetLayouts
	, const std::vector<VkPushConstantRange>& inPushConstantRanges
	, const std::vector<VkShaderModule>& inShaderModules
	, const std::vector<VertexInputAttribute>& inVertexInputAttributes
	, VkExtent2D inSwapchainExtent
	, EPrimitiveTopology inTopology
	, RasterizationState inRasterization
	, VkRenderPass inRenderPass)
{
	device = inDevice;

	if (!createPipelineLayout(inDescriptorSetLayouts, inPushConstantRanges, pipelineLayout))
	{
		return;
	}

	if (!createPipeline(inShaderModules, inVertexInputAttributes, inSwapchainExtent, inTopology, inRasterization, inRenderPass, pipeline))
	{
		return;
	}
}

VulkanPipeline::~VulkanPipeline()
{
	vkDestroyPipeline(device, pipeline, nullptr);
	vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
}

bool VulkanPipeline::createPipelineLayout(const std::vector<VkDescriptorSetLayout>& inDescriptorSetLayouts
	, const std::vector<VkPushConstantRange>& inPushConstantRanges
	, VkPipelineLayout& outPipelineLayout)
{
	VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
	pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	pipelineLayoutInfo.pushConstantRangeCount = (uint32_t)inPushConstantRanges.size();
	pipelineLayoutInfo.pPushConstantRanges = inPushConstantRanges.data();
	pipelineLayoutInfo.setLayoutCount = (uint32_t)inDescriptorSetLayouts.size();
	pipelineLayoutInfo.pSetLayouts = inDescriptorSetLayouts.data();

	VkResult result = vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &outPipelineLayout);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreatePipelineLayout failed" << std::endl;
		return false;
	}
	return true;
}

bool VulkanPipeline::createPipeline(const std::vector<VkShaderModule>& inShaderModules
	, const std::vector<VertexInputAttribute>& inVertexInputAttributes
	, VkExtent2D inSwapchainExtent
	, EPrimitiveTopology inTopology
	, RasterizationState inRasterization
	, VkRenderPass inRenderPass
	, VkPipeline& outPipeline)
{
	std::vector<VkPipelineShaderStageCreateInfo> vkShaderStages;
	createVkPipelineShaderStageCreateInfos(inShaderModules, vkShaderStages);

	VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
	vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

	uint32_t vertexInputBinding = 0;
	uint32_t vertexInputSize = 0;
	std::vector<VkVertexInputAttributeDescription> vkInputAttributeDescriptions;
	createVkInputAttributeDescriptions(inVertexInputAttributes, vertexInputBinding, vkInputAttributeDescriptions, vertexInputSize);
	vertexInputInfo.vertexAttributeDescriptionCount = (uint32_t)vkInputAttributeDescriptions.size();
	vertexInputInfo.pVertexAttributeDescriptions = vkInputAttributeDescriptions.data();

	VkVertexInputBindingDescription bindingDescription = createVkVertexInputBindingDescription(vertexInputBinding, vertexInputSize);
	vertexInputInfo.vertexBindingDescriptionCount = 1;
	vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;

	VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
	inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	inputAssembly.topology = getVkPrimitiveTopology(inTopology);
	inputAssembly.primitiveRestartEnable = VK_FALSE;

	VkViewport viewport{};
	viewport.x = 0.0f;
	viewport.y = 0.0f;
	viewport.width = (float)inSwapchainExtent.width;
	viewport.height = (float)inSwapchainExtent.height;
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = inSwapchainExtent;

	std::vector<VkDynamicState> dynamicStates =
	{
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo dynamicState{};
	dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicState.dynamicStateCount = (uint32_t)dynamicStates.size();
	dynamicState.pDynamicStates = dynamicStates.data();

	VkPipelineViewportStateCreateInfo viewportState{};
	viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportState.viewportCount = 1;
	viewportState.pViewports = &viewport;
	viewportState.scissorCount = 1;
	viewportState.pScissors = &scissor;

	VkPipelineRasterizationStateCreateInfo rasterizer{};
	rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterizer.depthClampEnable = VK_FALSE;
	rasterizer.rasterizerDiscardEnable = VK_FALSE;
	rasterizer.polygonMode = getVkPolygonMode(inRasterization.polygonMode);
	rasterizer.lineWidth = 1.0f;
	rasterizer.cullMode = getVkCullingMode(inRasterization.cullingMode);
	rasterizer.frontFace = getVkFrontFace(inRasterization.frontFace);
	rasterizer.depthBiasEnable = VK_FALSE;
	rasterizer.depthBiasConstantFactor = 0.0f; // Optional
	rasterizer.depthBiasClamp = 0.0f; // Optional
	rasterizer.depthBiasSlopeFactor = 0.0f; // Optional

	VkPipelineMultisampleStateCreateInfo multisampling{};
	multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisampling.sampleShadingEnable = VK_FALSE;
	multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisampling.minSampleShading = 1.0f; // Optional
	multisampling.pSampleMask = nullptr; // Optional
	multisampling.alphaToCoverageEnable = VK_FALSE; // Optional
	multisampling.alphaToOneEnable = VK_FALSE; // Optional

	VkPipelineColorBlendAttachmentState colorBlendAttachment{};
	colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	colorBlendAttachment.blendEnable = VK_FALSE;
	colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
	colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
	colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD; // Optional
	colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
	colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
	colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD; // Optional

	VkPipelineColorBlendStateCreateInfo colorBlending{};
	colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlending.logicOpEnable = VK_FALSE;
	colorBlending.logicOp = VK_LOGIC_OP_COPY; // Optional
	colorBlending.attachmentCount = 1;
	colorBlending.pAttachments = &colorBlendAttachment;
	colorBlending.blendConstants[0] = 0.0f; // Optional
	colorBlending.blendConstants[1] = 0.0f; // Optional
	colorBlending.blendConstants[2] = 0.0f; // Optional
	colorBlending.blendConstants[3] = 0.0f; // Optional

	VkPipelineDepthStencilStateCreateInfo depthStencil{};
	depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthStencil.depthTestEnable = VK_TRUE;
	depthStencil.depthWriteEnable = VK_TRUE;
	depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
	depthStencil.stencilTestEnable = VK_FALSE;
	depthStencil.front = {};
	depthStencil.back = {};

	VkGraphicsPipelineCreateInfo pipelineInfo{};
	pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineInfo.stageCount = (uint32_t)vkShaderStages.size();
	pipelineInfo.pStages = vkShaderStages.data();
	pipelineInfo.pVertexInputState = &vertexInputInfo;
	pipelineInfo.pInputAssemblyState = &inputAssembly;
	pipelineInfo.pViewportState = &viewportState;
	pipelineInfo.pRasterizationState = &rasterizer;
	pipelineInfo.pMultisampleState = &multisampling;
	pipelineInfo.pDepthStencilState = &depthStencil;
	pipelineInfo.pColorBlendState = &colorBlending;
	pipelineInfo.pDynamicState = &dynamicState;

	pipelineInfo.layout = pipelineLayout;
	pipelineInfo.renderPass = inRenderPass;
	pipelineInfo.subpass = 0;
	pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
	pipelineInfo.basePipelineIndex = -1;

	VkResult result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreateGraphicsPipeline failed" << std::endl;
		return false;
	}

	return true;
}