#include "RenderBackend_Vulkan/VulkanDevice.h"

#include <algorithm>
#include <iostream>
#include <set>

#include "Core/Engine.h"
#include "Core/FileSystem.h"
#include "Core/ResourcesManager.h"
#include "Core/ResourceHandle.h"
#include "Core/Resources/Texture.h"
#include "Render/Renderer.h"
#include "Render/Resources/MaterialProxy.h"
#include "Render/Resources/TextureProxy.h"
#include "RenderBackend/PipelineDesc.h"
#include "RenderBackend/ShaderBlocks.h"
#include "RenderBackend/ShaderStructs.h"
#include "RenderBackend_Vulkan/VulkanBuffer.h"
#include "RenderBackend_Vulkan/VulkanCommandQueue.h"
#include "RenderBackend_Vulkan/VulkanConfig.h"
#include "RenderBackend_Vulkan/VulkanImage.h"
#include "RenderBackend_Vulkan/VulkanInstance.h"
#include "RenderBackend_Vulkan/VulkanPipeline.h"
#include "RenderBackend_Vulkan/VulkanSwapchain.h"
#include "RenderBackend_Vulkan/VulkanShaderHelper.h"

namespace
{
	const std::vector<const char*> deviceExtensions =
	{
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
		VK_EXT_ROBUSTNESS_2_EXTENSION_NAME
	};

	uint32_t getVkBufferType(EBufferType inType)
	{
		switch (inType)
		{
		case EBufferType::VERTEX_ARRAY:
			ensure(false);
			return 0; // should not be needed
			break;
		case EBufferType::VERTICES:
			return VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
			break;
		case EBufferType::INDICES:
			return VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
			break;
		}
		ensure(false);
		return 0;
	}
}

bool VulkanDevice::initialize(const VulkanInstance& inInstance, VkSurfaceKHR inSurface)
{
	if (!pickPhysicalDevice(inInstance.getInstance(), inSurface, physicalDevice))
	{
		return false;
	}

	if (!createLogicalDevice(inInstance.getInstance(), inSurface))
	{
		return false;
	}

	createCommandQueues(queueFamilyIndices);

	VkPhysicalDeviceProperties physicalDeviceProperties;
	vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
	minUniformBufferOffsetAlignment = (uint32_t)physicalDeviceProperties.limits.minUniformBufferOffsetAlignment;
	maxUniformBufferRange = (uint32_t)physicalDeviceProperties.limits.maxUniformBufferRange;

	DescriptorPoolElement uniformBufferDescriptorSetPoolElement;
	uniformBufferDescriptorSetPoolElement.count = vulkanConfig::maxUniformBufferDescriptorSet;
	uniformBufferDescriptorSetPoolElement.type = EDescriptorType::UNIFORM_BUFFER_DYNAMIC;

	DescriptorPoolElement samplerDescriptorSetPoolElement;
	samplerDescriptorSetPoolElement.count = vulkanConfig::imageArraySize;
	samplerDescriptorSetPoolElement.type = EDescriptorType::SAMPLER;

	DescriptorPoolElement imageDescriptorSetPoolElement;
	imageDescriptorSetPoolElement.count = vulkanConfig::maxImageDescriptorSet;
	imageDescriptorSetPoolElement.type = EDescriptorType::IMAGE;
	
	const uint8_t maxSets = uniformBufferDescriptorSetPoolElement.count + samplerDescriptorSetPoolElement.count + imageDescriptorSetPoolElement.count;
	if (!descriptorPool.initialize(*this, { uniformBufferDescriptorSetPoolElement, samplerDescriptorSetPoolElement, imageDescriptorSetPoolElement }, maxSets))
	{
		return false;
	}

	// frame data - material data, no fixed descriptor set since their layout changes depending on shaders
	if (!createUniformBuffers(FRAME_COUNT, vulkanConfig::frameBufferSize, frameDataBuffers))
	{
		return false;
	}

	std::vector<GPUAllocHandle> materialBuffers;
	if (!createUniformBuffers(1, vulkanConfig::materialBufferSize, materialBuffers))
	{
		return false;
	}
	materialDataBuffer = materialBuffers[0];

	// texture data
	if (!createTextureSampler())
	{
		return false;
	}

	//if (!descriptorPool.createDescriptorSets(textureDescriptorSetLayout, textureLayoutBindings, textureDescriptorSetCount, textureDescriptorSets))
	//{
	//	return false;
	//}

	//std::vector<DescriptorSetBindingData> textureBindingDatas;
	//if (!descriptorPool.updateDescriptorSet(*this, textureLayoutBindings, textureBindingDatas, textureDescriptorSets))
	//{
	//	return false;
	//}

	return true;
}

void VulkanDevice::shutdown()
{
	geometryRenderPass.free(*this);

	descriptorPool.shutdown();

	vkDestroySampler(device, sampler, nullptr);

	for (size_t i = 0; i < frameDataBuffers.size(); ++i)
	{
		destroyBuffer(frameDataBuffers[i]);
	}

	for (size_t i = 0; i < commandQueues.size(); ++i)
	{
		commandQueues[i].free();
	}


	vkDestroyDevice(device, nullptr);
}

uint32_t VulkanDevice::compileShaderProgram(const std::vector<std::string_view>& inShaderPaths)
{
	uint32_t shaderProgram = findShaderProgram(inShaderPaths);
	if (shaderProgram != GPURESOURCE_INVALID_ID)
	{
		return shaderProgram;
	}

	ShaderProgram& program = shaderPrograms.emplace_back();
	
	for (uint8_t i = 0; i < inShaderPaths.size(); ++i)
	{
		std::string_view shaderPath = inShaderPaths[i];
		if (shaderPath.empty())
			continue;

		uint32_t shaderHandle = findShader(shaderPath);
		if (shaderHandle == GPURESOURCE_INVALID_ID)
		{
			shaderHandle = compileShader(shaderPath);
		}

		const Shader& shader = getShader(shaderHandle);
		program.shaders[(uint8_t)shader.stage] = shaderHandle;
		
		if (shader.stage == EShaderStage::VERTEX)
		{
			program.vertexInputs = shader.vertexInputAttributes;
		}
		
		for (uint32_t i = 0; i < shader.shaderSetBindings.size(); ++i)
		{
			const ShaderSetBinding& shaderSetBinding = shader.shaderSetBindings[i];
			if (!shaderSetBinding.isValid())
			{
				continue;
			}

			ShaderSetBinding& programSetBinding = program.shaderSetBindings[i];
			if (programSetBinding.isValid())
			{
				ensure(shaderSetBinding.set == programSetBinding.set
					&& shaderSetBinding.binding == programSetBinding.binding
					&& shaderSetBinding.type == programSetBinding.type);

				programSetBinding.stage |= shaderSetBinding.stage;
			}
			else
			{
				programSetBinding = shaderSetBinding;
			}
		}

		program.materialBindings.insert(program.materialBindings.end(), shader.materialBindings.begin(), shader.materialBindings.end());
		program.materialBindingsSize += shader.materialBindingsSize;

		std::sort(program.materialBindings.begin(), program.materialBindings.end(),
			[](const ShaderParameter& inA, const ShaderParameter& inB)
			{
				return inA.binding < inB.binding;
			});

		program.pushConstants.insert(program.pushConstants.end(), shader.pushConstants.begin(), shader.pushConstants.end());
		program.pushConstantsSize += shader.pushConstantsSize;

		if (shader.pushConstantsSize > 0)
		{
			VkPushConstantRange range;
			range.stageFlags = shader::getVkShaderStageFlags(shader.stage);
			range.size = shader.pushConstantsSize;
			range.offset = 0; // todo
			program.pushConstantRanges[(uint8_t)shader.stage] = range;
		}
	}

	std::vector<DescriptorSetLayoutBinding> frameLayoutBindings;
	std::vector<DescriptorSetLayoutBinding> textureLayoutBindings;
	std::vector<DescriptorSetLayoutBinding> materialLayoutBindings;

	for (const ShaderSetBinding& shaderSetBinding : program.shaderSetBindings)
	{
		EDescriptorSet set = (EDescriptorSet)shaderSetBinding.set;
		switch (set)
		{
		case EDescriptorSet::FRAME:
			VulkanDescriptorPool::createOrUpdateDescriptorSetBinding(frameLayoutBindings, shaderSetBinding.descriptorType, shaderSetBinding.binding, shaderSetBinding.stage, shaderSetBinding.descriptorCount);
			break;
		case EDescriptorSet::TEXTURE:
			VulkanDescriptorPool::createOrUpdateDescriptorSetBinding(textureLayoutBindings, shaderSetBinding.descriptorType, shaderSetBinding.binding, shaderSetBinding.stage, shaderSetBinding.descriptorCount);
			break;
		case EDescriptorSet::MATERIAL:
			VulkanDescriptorPool::createOrUpdateDescriptorSetBinding(materialLayoutBindings, shaderSetBinding.descriptorType, shaderSetBinding.binding, shaderSetBinding.stage, shaderSetBinding.descriptorCount);
			break;
		}
	}

	if (frameLayoutBindings.size() > 0)
	{
		program.layouts[(uint8_t)EDescriptorSet::FRAME] = descriptorPool.getOrCreateDescriptorSetLayout(frameLayoutBindings);
	}
	if (textureLayoutBindings.size() > 0)
	{
		program.layouts[(uint8_t)EDescriptorSet::TEXTURE] = descriptorPool.getOrCreateDescriptorSetLayout(textureLayoutBindings);
	}
	if (materialLayoutBindings.size() > 0)
	{
		program.layouts[(uint8_t)EDescriptorSet::MATERIAL] = descriptorPool.getOrCreateDescriptorSetLayout(materialLayoutBindings);
	}
	
	return (uint32_t)shaderPrograms.size() - 1;
}

void VulkanDevice::getShaderProgramParameters(uint32_t inShaderProgram, std::vector<ShaderParameter>& outParameters, uint32_t& outParametersSize) const
{
	const ShaderProgram& shaderProgram = shaderPrograms[inShaderProgram];
	outParameters =	shaderPrograms[inShaderProgram].materialBindings;
	outParametersSize = shaderProgram.materialBindingsSize;
}

void VulkanDevice::setupMaterial(uint32_t inShaderProgram
	, std::array<uint32_t, FRAME_COUNT>& outFrameDescriptorSets
	, uint32_t& outTextureDescriptorSet
	, uint32_t& outMaterialDescriptorSet)
{
	const ShaderProgram& shaderProgram = getShaderProgram(inShaderProgram);

	std::vector<uint32_t> frameSetHandles;
	uint32_t frameLayoutHandle = shaderProgram.layouts[(uint8_t)EDescriptorSet::FRAME];
	VkDescriptorSetLayout frameLayout = descriptorPool.getDescriptorSetLayout(frameLayoutHandle);

	if (descriptorPool.getDescriptorSet(frameLayoutHandle, 0) == UINT32_MAX)
	{
		if (!descriptorPool.createDescriptorSets(frameLayout, FRAME_COUNT, frameSetHandles))
		{
			std::cerr << "Error: createMaterialData failed on frame descriptor set" << std::endl;
			return;
		}
	}
	else
	{
		for (uint32_t i = 0; i < FRAME_COUNT; ++i)
		{
			frameSetHandles.push_back(descriptorPool.getDescriptorSet(frameLayoutHandle, i));
		}
	}

	ensure(frameSetHandles.size() == 2);
	outFrameDescriptorSets[0] = frameSetHandles[0];
	outFrameDescriptorSets[1] = frameSetHandles[1];

	// todo: texture management module
	outTextureDescriptorSet = 0;

	std::vector<uint32_t> materialSetHandles;
	uint32_t materialLayoutHandle = shaderProgram.layouts[(uint8_t)EDescriptorSet::MATERIAL];
	VkDescriptorSetLayout materialLayout = descriptorPool.getDescriptorSetLayout(materialLayoutHandle);

	if (descriptorPool.getDescriptorSet(materialLayoutHandle, 0) == UINT32_MAX)
	{
		const uint8_t materialSetCount = 1;
		if (!descriptorPool.createDescriptorSets(materialLayout, materialSetCount, materialSetHandles))
		{
			std::cerr << "Error: createMaterialData failed on material descriptor set" << std::endl;
			return;
		}
	}
	else
	{
		materialSetHandles.push_back(descriptorPool.getDescriptorSet(materialLayoutHandle, 0));
	}

	ensure(materialSetHandles.size() == 1);
	outMaterialDescriptorSet = materialSetHandles[0];
}

BufferHandle VulkanDevice::pushMaterialData(void* inData, uint32_t inSize)
{
	BufferHandle handle = getBuffer(materialDataBuffer).push_back(inData, inSize, minUniformBufferOffsetAlignment);
	handle.handle = materialDataBuffer.id;
	return handle;

	// todo: top prio
	// I have MaterialParameters which are just a map of values from the gameplay side
	// Now I have to map them to actual memory
	// So i need to have the precise schema of the bindings, but I never memorize'd it
	// So I might need to go back to the reflection and have an array where I register every parameter
	// set =
	// binding =
	// name = 
	// type =
	// size = 
	// and I'll need to actually figure out the data alignment thing also
	//const ShaderProgram& shaderProgram = shaderPrograms[inShaderProgram];

	//uint32_t totalSize = 0;
	//for (uint32_t i = 0; i < shaderProgram.materialBindings.size(); ++i)
	//{
	//	const ShaderParameter& binding = shaderProgram.materialBindings[i];
	//	totalSize += binding.size;
	//}

	//VulkanBuffer& buffer = getBuffer(materialDataBuffer);
	//BufferHandle handle = buffer.reserve(totalSize, minUniformBufferOffsetAlignment);

	// todo: all of this should be done when gameplay changes the value
	// if doing it at that time, we already know the type that's coming in, skipping the variant stuff
	// skipping the map, and then skipping all the testing that needs to be done when proxy is dirty
	// all of this becomes one memcpy
	// the only thing needed is the material needs to have the bind groups
	// which will be a tad bit dirty at creation but leads to so much clean stuff down the road its worth it
	
	// todo: figure out layout differences

	// todo: buffer method to 0 out a portion

}

uint32_t VulkanDevice::findShaderProgram(const std::vector<std::string_view>& inShaderPaths) const
{
	ShaderProgram::ShaderSet newShaderSet;
	for (uint32_t i = 0; i < shaders.size(); ++i)
	{
		std::string_view shaderPath = inShaderPaths[i];
		uint32_t shaderHandle = findShader(shaderPath);
		if (shaderHandle == UINT32_MAX)
		{
			return UINT32_MAX;
		}
		newShaderSet[i] = shaderHandle;
	}

	for (uint32_t i = 0; i < shaderPrograms.size(); ++i)
	{
		const ShaderProgram& shaderProgram = shaderPrograms[i];
		if (shaderProgram.equals(newShaderSet))
		{
			return i;
		}
	}

	return UINT32_MAX;
}

uint32_t VulkanDevice::findShader(std::string_view inPath) const
{
	for (uint32_t i = 0; i < shaders.size(); ++i)
	{
		if (shaders[i].path == inPath)
		{
			return i;
		}
	}

	return RESOURCE_INVALID_ID;
}

uint32_t VulkanDevice::compileShader(std::string_view inPath)
{
	Shader& shader = shaders.emplace_back();
	shader.path = inPath;
	if (inPath.find(".vert") != std::string_view::npos)
	{
		shader.stage = EShaderStage::VERTEX;
	}
	else if (inPath.find(".frag") != std::string_view::npos)
	{
		shader.stage = EShaderStage::FRAGMENT;
	}

	std::string shaderPath = File::getShadersDir() + inPath.data();
	std::vector<char> fileContent;
	if (!File::readFile(shaderPath, fileContent))
	{
		std::cerr << "Error: could not read shader " << shaderPath << std::endl;
		return GPURESOURCE_INVALID_ID;
	}

	shader::extractShaderStructure(fileContent, shader);
	shader::createVkShaderModule(device, fileContent, shader.handle);

	uint32_t handle = (uint32_t)(shaders.size()) - 1;
	std::cerr << "Shader " << shaderPath << "compiled " << handle << std::endl;
	return handle;
}

uint32_t VulkanDevice::findPipeline(size_t inHash)
{
	for (uint32_t i = 0; i < pipelines.size(); ++i)
	{
		const VulkanPipeline& pipeline = pipelines[i];
		if (pipeline.getHash() == inHash)
		{
			return i;
		}
	}

	return RESOURCE_INVALID_ID;
}

uint32_t VulkanDevice::createPipeline(const PipelineDesc& inDesc)
{
	VkRenderPass renderPass = VK_NULL_HANDLE;
	switch (inDesc.renderPass)
	{
	case ERenderPass::GEOMETRY:
		renderPass = getGeometryPass().getRenderPass();
		break;
	}

	const ShaderProgram& shaderProgram = shaderPrograms[inDesc.shaderProgram];

	std::vector<VkShaderModule> shaderModules(shaderProgram.shaders.size());
	for (uint32_t i = 0; i < shaderProgram.shaders.size(); ++i)
	{
		const Shader& shader = shaders[shaderProgram.shaders[i]];
		shaderModules[(uint8_t)shader.stage] = shader.handle;
	}

	std::vector<VkDescriptorSetLayout> setLayouts;
	for (uint32_t i = 0; i < shaderProgram.layouts.size(); ++i)
	{
		setLayouts.push_back(descriptorPool.getDescriptorSetLayout(shaderProgram.layouts[i]));
	}

	VkPipelineLayout pipelineLayout;
	VulkanPipeline::createPipelineLayout(device, setLayouts, shaderProgram.pushConstantRanges, pipelineLayout);
	
	VulkanPipeline& pipeline = pipelines.emplace_back(device
		, pipelineLayout
		, inDesc.topology
		, inDesc.rasterizationState
		, renderPass
		, shaderModules
		, shaderProgram.vertexInputs);
	return (uint32_t)pipelines.size() - 1;
}

void VulkanDevice::freeRenderPasses()
{
	geometryRenderPass.free(*this);
}
void VulkanDevice::initializeRenderPasses(const VulkanSwapchain& inSwapchain)
{
	geometryRenderPass.initialize(*this, inSwapchain);
}

//BufferHandle VulkanDevice::reserveMaterialBuffer(void* inData, uint32_t inSize)
//{
//	BufferHandle handle;
//	for (uint8_t i = 0; i < materialDataBuffers.size(); ++i)
//	{
//		VulkanBuffer& buffer = getBuffer(materialDataBuffers[i]);
//		handle = buffer.push_back(inData, inSize, minUniformBufferOffsetAlignment);
//	}
//	return handle;
//}

//////////////
void VulkanDevice::createCommandQueues(const QueueFamilyIndices& inQueueFamilyIndices)
{
	commandQueues.resize((uint8_t)EQueueFamily::COUNT);

	const uint32_t graphicsFamily = queueFamilyIndices.graphicsFamily.value();
	VulkanCommandQueue& graphicsCommandQueue = commandQueues[(uint8_t)EQueueFamily::GRAPHICS];
	graphicsCommandQueue.create(device, graphicsFamily);

	const uint32_t presentFamily = queueFamilyIndices.presentFamily.value();
	VulkanCommandQueue& presentCommandQueue = commandQueues[(uint8_t)EQueueFamily::PRESENT];
	presentCommandQueue.create(device, presentFamily);

	const uint32_t transferFamily = queueFamilyIndices.transferFamily.value();
	VulkanCommandQueue& transferCommandQueue = commandQueues[(uint8_t)EQueueFamily::TRANSFER];
	transferCommandQueue.create(device, transferFamily);
}

GPUAllocHandle VulkanDevice::createAndFillBuffer(size_t inSize, void* inData, EBufferType inType)
{
	const QueueFamilyIndices& indices = getQueueFamilyIndices();
	std::vector<uint32_t> queueFamilyIndices = { indices.transferFamily.value() };
	VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	VkMemoryPropertyFlags propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	GPUAllocHandle stagingBufferHandle = createBuffer(inSize, usage, queueFamilyIndices, propertyFlags);
	if (!stagingBufferHandle.isValid())
	{
		return false;
	}

	VulkanBuffer& stagingBuffer = getBuffer(stagingBufferHandle);
	stagingBuffer.mapAndFill(inData, inSize);

	usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | getVkBufferType(inType);
	propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	queueFamilyIndices.push_back(indices.graphicsFamily.value());
	GPUAllocHandle vertexBufferHandle = createBuffer(inSize, usage, queueFamilyIndices, propertyFlags);
	if (!vertexBufferHandle.isValid())
	{
		return false;
	}

	const VulkanBuffer& vertexBuffer = getBuffer(vertexBufferHandle);
	VulkanCommandQueue VulkanCommandQueue = getTransferCommandQueue();
	if (!VulkanCommandQueue.isValid())
	{
		VulkanCommandQueue = getGraphicsCommandQueue();
	}

	// note: need to do this cause previous buffer allocation has underlying vector reallocating so previous ref is stale
	stagingBuffer = getBuffer(stagingBufferHandle);
	VulkanCommandQueue.executeCopyBufferCommand(stagingBuffer.getBuffer(), vertexBuffer.getBuffer(), inSize);
	destroyBuffer(stagingBufferHandle);

	return vertexBufferHandle;
}

GPUAllocHandle VulkanDevice::createBuffer(VkDeviceSize inSize, VkBufferUsageFlags inUsage, const std::vector<uint32_t>& inQueueIndices, VkMemoryPropertyFlags inProperties)
{
	VkBufferCreateInfo bufferInfo{};
	bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferInfo.size = inSize;
	bufferInfo.usage = inUsage;

	if (inQueueIndices.size() >= 2)
	{
		bufferInfo.sharingMode = VK_SHARING_MODE_CONCURRENT;
	}
	else
	{
		bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	}

	bufferInfo.queueFamilyIndexCount = (uint32_t)inQueueIndices.size();
	bufferInfo.pQueueFamilyIndices = inQueueIndices.data();

	VkBuffer buffer;
	VkDeviceMemory memory;

	VkResult result = vkCreateBuffer(device, &bufferInfo, nullptr, &buffer);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreateBuffer Vertex failed" << std::endl;
		return false;
	}

	VkMemoryRequirements memRequirements;
	vkGetBufferMemoryRequirements(device, buffer, &memRequirements);

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = memRequirements.size;

	uint32_t memoryType = 0;
	VulkanDevice::findMemoryType(physicalDevice, memRequirements.memoryTypeBits, inProperties, memoryType);
	allocInfo.memoryTypeIndex = memoryType;

	result = vkAllocateMemory(device, &allocInfo, nullptr, &memory);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkAllocateMemory failed" << std::endl;
		return GPUAllocHandle::invalid;
	}

	result = vkBindBufferMemory(device, buffer, memory, 0);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkBindBufferMemory failed" << std::endl;
		return GPUAllocHandle::invalid;
	}

	buffers.push_back(VulkanBuffer(device, buffer, memory, allocInfo.allocationSize));
	return GPUAllocHandle((uint32_t)(buffers.size() - 1));
}

VulkanBuffer& VulkanDevice::getBuffer(GPUAllocHandle inHandle)
{
	return buffers.at(inHandle.id);
}

const VulkanBuffer& VulkanDevice::getBuffer(GPUAllocHandle inHandle) const
{
	return buffers.at(inHandle.id);
}

void VulkanDevice::destroyBuffer(GPUAllocHandle handle)
{
	VulkanBuffer& VulkanBuffer = buffers.at(handle.id);
	vkDestroyBuffer(device, VulkanBuffer.getBuffer(), nullptr);
	vkFreeMemory(device, VulkanBuffer.getMemory(), nullptr);
}

void VulkanDevice::resetFrameData(uint32_t inFrameId)
{
	VulkanBuffer& buffer = getBuffer(frameDataBuffers[inFrameId]);
	buffer.reset();
}

BufferHandle VulkanDevice::pushFrameData(void* inData, uint32_t inSize, VulkanBuffer& inBuffer)
{
	return inBuffer.push_back(inData, inSize, minUniformBufferOffsetAlignment);
}

const uint8_t* VulkanDevice::getMaterialInstanceBuffer(BufferHandle inHandle) const
{
	// todo: should be determined dynamically
	const uint32_t bufferHandle = 0;
	const uint8_t* memory = (uint8_t*)getBuffer(materialDataBuffer).getMappedMemory();
	return memory + inHandle.offset;
}

GPUAllocHandle VulkanDevice::createImage(const uint8_t* inData, size_t inWidth, size_t inHeight, size_t inNrChannels)
{
	VkDeviceSize imageSize = inWidth * inHeight * inNrChannels;

	VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	VkMemoryPropertyFlags properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
	const QueueFamilyIndices& indices = getQueueFamilyIndices();
	std::vector<uint32_t> queueFamilyIndices = { indices.transferFamily.value() };
	GPUAllocHandle dataBufferHandle = createBuffer(imageSize, usage, queueFamilyIndices, properties);
	if (!dataBufferHandle.isValid())
	{
		return false;
	}

	VulkanBuffer& VulkanBuffer = getBuffer(dataBufferHandle);
	VulkanBuffer.mapAndFill((void*)inData, imageSize);

	// note: format forced at texture level
	VkFormat format = VK_FORMAT_R8G8B8A8_SRGB;
	VkImageTiling tiling = VK_IMAGE_TILING_OPTIMAL;
	usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
	properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
	queueFamilyIndices.push_back(indices.graphicsFamily.value());
	GPUAllocHandle imageHandle = createImage((uint32_t)inWidth, (uint32_t)inHeight, format, tiling, usage, queueFamilyIndices, properties);
	if (!imageHandle.isValid())
	{
		return false;
	}

	VkImageLayout oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkImageLayout newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	VulkanImage& VulkanImage = getImage(imageHandle);
	getTransferCommandQueue().executeTransitionImageLayoutCommand(VulkanImage.getImage(), format, oldLayout, newLayout);
	getTransferCommandQueue().executeCopyBufferToImageCommand(VulkanBuffer.getBuffer(), VulkanImage.getImage(), (uint32_t)inWidth, (uint32_t)inHeight);

	oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	getGraphicsCommandQueue().executeTransitionImageLayoutCommand(VulkanImage.getImage(), format, oldLayout, newLayout);
	destroyBuffer(dataBufferHandle);

	VkImageAspectFlags aspectFlags = VK_IMAGE_ASPECT_COLOR_BIT;
	VkImageView view = VulkanImage::createImageView(device, VulkanImage.getImage(), format, aspectFlags);
	VulkanImage.setTextureView(view);

	return imageHandle;
}

GPUAllocHandle VulkanDevice::createImage(uint32_t inWidth, uint32_t inHeight, VkFormat inFormat, VkImageTiling inTiling, VkImageUsageFlags inUsage, const std::vector<uint32_t>& inQueueIndices, VkMemoryPropertyFlags inProperties)
{
	VkImage image;
	VkDeviceMemory memory;

	VkImageCreateInfo imageInfo{};
	imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	imageInfo.imageType = VK_IMAGE_TYPE_2D;
	imageInfo.extent.width = (uint32_t)inWidth;
	imageInfo.extent.height = (uint32_t)inHeight;
	imageInfo.extent.depth = 1;
	imageInfo.mipLevels = 1;
	imageInfo.arrayLayers = 1;
	imageInfo.format = inFormat;
	imageInfo.tiling = inTiling;
	imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	imageInfo.usage = inUsage;
	imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;

	if (inQueueIndices.size() >= 2)
	{
		imageInfo.sharingMode = VK_SHARING_MODE_CONCURRENT;
	}
	else
	{
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	}

	imageInfo.queueFamilyIndexCount = (uint32_t)inQueueIndices.size();
	imageInfo.pQueueFamilyIndices = inQueueIndices.data();

	VkResult result = vkCreateImage(getDevice(), &imageInfo, nullptr, &image);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreateImage failed" << std::endl;
		return false;
	}

	VkMemoryRequirements memRequirements;
	vkGetImageMemoryRequirements(getDevice(), image, &memRequirements);

	VkMemoryAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocInfo.allocationSize = memRequirements.size;

	uint32_t memoryType;
	VulkanDevice::findMemoryType(getPhysicalDevice(), memRequirements.memoryTypeBits, inProperties, memoryType);
	allocInfo.memoryTypeIndex = memoryType;

	result = vkAllocateMemory(getDevice(), &allocInfo, nullptr, &memory);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkAllocateMemory failed" << std::endl;
		return false;
	}
	vkBindImageMemory(getDevice(), image, memory, 0);

	images.push_back(VulkanImage(device, image, memory));
	return GPUAllocHandle((uint32_t)(images.size() - 1));
}

VulkanImage& VulkanDevice::getImage(GPUAllocHandle inHandle)
{
	return images.at(inHandle.id);
}

const VulkanImage& VulkanDevice::getImage(GPUAllocHandle inHandle) const
{
	return images.at(inHandle.id);
}

void VulkanDevice::destroyImage(GPUAllocHandle inHandle)
{
	VulkanImage& image = images.at(inHandle.id);

	vkDestroyImage(device, image.getImage(), nullptr);
	vkDestroyImageView(device, image.getView(), nullptr);
	vkFreeMemory(device, image.getMemory(), nullptr);

	image = VulkanImage(VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE);
}

uint32_t VulkanDevice::addTexture(ResourceHandle inTexture)
{
	const Texture* texture = engine::getResources()->getTexture(inTexture);
	ensure(texture);
	
	TextureProxy& textureProxy = render::getRenderer()->getTextureProxy(texture->getProxyHandle());

	const VulkanImage& image = getImage(textureProxy.getHandle());

	VkDescriptorImageInfo imageInfos;
	imageInfos.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	imageInfos.sampler = VK_NULL_HANDLE;
	imageInfos.imageView = image.getView();

	// todo: texture management
	// > check if there is an available slot, if not create a new descriptorSet
	// > reserve multiple slots in the same descriptorset
	uint32_t textureSlot = getAvailableTextureSlot();
	VkDescriptorSet set = textureDescriptorSets[0];

	VkWriteDescriptorSet writeDescriptorSet{};
	writeDescriptorSet.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	writeDescriptorSet.dstSet = set;
	writeDescriptorSet.dstBinding = 0;
	writeDescriptorSet.dstArrayElement = textureSlot;
	writeDescriptorSet.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
	writeDescriptorSet.descriptorCount = 1;
	writeDescriptorSet.pImageInfo = &imageInfos;

	vkUpdateDescriptorSets(device, 1, &writeDescriptorSet, 0, nullptr);

	return textureSlot;
}

uint8_t VulkanDevice::getAvailableTextureSlot()
{
	if (nextTextureAvailableSlot == vulkanConfig::imageArraySize)
	{
		ensure(false);
		return UINT8_MAX;
	}

	const uint8_t slot = nextTextureAvailableSlot;
	nextTextureAvailableSlot++;

	return slot;
}

bool VulkanDevice::createUniformBuffer(VkDeviceSize inBufferSize
	, GPUAllocHandle& outBufferHandle)
{
	constexpr VkBufferUsageFlags usageFlags = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
	const QueueFamilyIndices& indices = getQueueFamilyIndices();
	std::vector<uint32_t> queueFamilyIndices = { indices.transferFamily.value(), indices.graphicsFamily.value() };
	constexpr VkMemoryPropertyFlags memoryFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	outBufferHandle = createBuffer(inBufferSize, usageFlags, queueFamilyIndices, memoryFlags);
	VulkanBuffer& buffer = getBuffer(outBufferHandle);
	buffer.map(inBufferSize);

	return true;
}

bool VulkanDevice::createUniformBuffers(uint8_t inCount
	, VkDeviceSize inBufferSize
	, std::vector<GPUAllocHandle>& outBufferHandles)
{
	constexpr VkBufferUsageFlags usageFlags = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
	const QueueFamilyIndices& indices = getQueueFamilyIndices();
	std::vector<uint32_t> queueFamilyIndices = { indices.transferFamily.value(), indices.graphicsFamily.value() };
	constexpr VkMemoryPropertyFlags memoryFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

	for (size_t i = 0; i < inCount; ++i)
	{
		GPUAllocHandle bufferHandle = createBuffer(inBufferSize, usageFlags, queueFamilyIndices, memoryFlags);
		outBufferHandles.push_back(bufferHandle);

		VulkanBuffer& buffer = getBuffer(outBufferHandles[i]);
		buffer.map(inBufferSize);
	}

	return true;
}

bool VulkanDevice::createTextureSampler()
{
	VkSamplerCreateInfo samplerInfo{};
	samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	samplerInfo.magFilter = VK_FILTER_LINEAR;
	samplerInfo.minFilter = VK_FILTER_LINEAR;
	samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.anisotropyEnable = VK_TRUE;

	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(physicalDevice, &properties);

	samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
	samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
	samplerInfo.unnormalizedCoordinates = VK_FALSE;
	samplerInfo.compareEnable = VK_FALSE;
	samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
	samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	samplerInfo.mipLodBias = 0.0f;
	samplerInfo.minLod = 0.0f;
	samplerInfo.maxLod = 0.0f;

	VkResult result = vkCreateSampler(device, &samplerInfo, nullptr, &sampler);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreateSampler failed" << std::endl;
		return false;
	}

	return true;
}

QueueFamilyIndices VulkanDevice::findQueueFamilies(VkPhysicalDevice inDevice, VkSurfaceKHR inSurface)
{
	QueueFamilyIndices indices;

	uint32_t queueFamilyCount = 0;
	vkGetPhysicalDeviceQueueFamilyProperties(inDevice, &queueFamilyCount, nullptr);

	std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
	vkGetPhysicalDeviceQueueFamilyProperties(inDevice, &queueFamilyCount, queueFamilies.data());

	for (uint32_t i = 0; i < queueFamilies.size(); ++i)
	{
		const auto& queueFamily = queueFamilies[i];
		if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
		{
			indices.graphicsFamily = i;
		}

		if (queueFamily.queueFlags & VK_QUEUE_TRANSFER_BIT
			&& !(queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT))
		{
			indices.transferFamily = i;
		}

		VkBool32 presentSupport = false;
		vkGetPhysicalDeviceSurfaceSupportKHR(inDevice, i, inSurface, &presentSupport);
		if (presentSupport)
		{
			indices.presentFamily = i;
		}
	}

	return indices;
}

bool VulkanDevice::findMemoryType(VkPhysicalDevice inPhysicalDevice, uint32_t inTypeFilter, VkMemoryPropertyFlags inProperties, uint32_t& outMemoryType)
{
	VkPhysicalDeviceMemoryProperties memProperties;
	vkGetPhysicalDeviceMemoryProperties(inPhysicalDevice, &memProperties);

	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
	{
		if (inTypeFilter & (1 << i) && (memProperties.memoryTypes[i].propertyFlags & inProperties) == inProperties)
		{
			outMemoryType = i;
			return true;
		}
	}

	std::cerr << "Error: findMemoryType failed" << std::endl;
	return false;
}

bool VulkanDevice::checkDeviceExtensionSupport(VkPhysicalDevice inPhysicalDevice)
{
	uint32_t extensionCount;
	vkEnumerateDeviceExtensionProperties(inPhysicalDevice, nullptr, &extensionCount, nullptr);

	std::vector<VkExtensionProperties> availableExtensions(extensionCount);
	vkEnumerateDeviceExtensionProperties(inPhysicalDevice, nullptr, &extensionCount, availableExtensions.data());

	std::set<std::string> requiredExtensions(deviceExtensions.begin(), deviceExtensions.end());
	for (const auto& extension : availableExtensions)
	{
		requiredExtensions.erase(extension.extensionName);
	}
	return requiredExtensions.empty();
}

int VulkanDevice::ratePhysicalDevice(VkPhysicalDevice inPhysicalDevice, VkSurfaceKHR inSurface)
{
	QueueFamilyIndices indices = findQueueFamilies(inPhysicalDevice, inSurface);
	if (!indices.isComplete())
	{
		return 0;
	}

	bool bExtensionsSupported = checkDeviceExtensionSupport(inPhysicalDevice);
	if (!bExtensionsSupported)
	{
		return 0;
	}

	VulkanSwapchain::SwapchainSupportDetails swapchainDetails = VulkanSwapchain::querySwapchainSupport(inPhysicalDevice, inSurface);
	if (swapchainDetails.formats.empty() || swapchainDetails.presentModes.empty())
	{
		return 0;
	}

	VkPhysicalDeviceProperties deviceProperties;
	vkGetPhysicalDeviceProperties(inPhysicalDevice, &deviceProperties);

	VkPhysicalDeviceFeatures supportedFeatures;
	vkGetPhysicalDeviceFeatures(inPhysicalDevice, &supportedFeatures);
	if (!supportedFeatures.geometryShader || !supportedFeatures.samplerAnisotropy)
	{
		return 0;
	}

	VkPhysicalDeviceRobustness2FeaturesEXT robustness2Features = {};
	robustness2Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT;

	VkPhysicalDeviceFeatures2 deviceFeatures2 = {};
	deviceFeatures2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
	deviceFeatures2.pNext = &robustness2Features;

	vkGetPhysicalDeviceFeatures2(inPhysicalDevice, &deviceFeatures2);
	// note: to enable VK_NULL_HANDLE in shaders, for texture array
	if (robustness2Features.nullDescriptor == VK_FALSE)
	{
		return 0;
	}

	int score = 0;

	if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
	{
		score += 1000;
	}

	if (!supportedFeatures.geometryShader)
	{
		score += deviceProperties.limits.maxImageDimension2D;
	}

	return score;
}

bool VulkanDevice::pickPhysicalDevice(VkInstance inInstance, VkSurfaceKHR inSurface, VkPhysicalDevice& outPhysicalDevice)
{
	uint32_t physicalDeviceCount = 0;
	vkEnumeratePhysicalDevices(inInstance, &physicalDeviceCount, nullptr);
	if (physicalDeviceCount == 0)
	{
		std::cerr << "Error: No physical devices" << std::endl;
		return false;
	}

	std::vector<VkPhysicalDevice> physicalDevices(physicalDeviceCount);
	vkEnumeratePhysicalDevices(inInstance, &physicalDeviceCount, physicalDevices.data());

	std::vector<std::pair<int, VkPhysicalDevice>> ratedDevices;
	for (const auto& physicalDevice : physicalDevices)
	{
		int score = ratePhysicalDevice(physicalDevice, inSurface);
		if (score > 0)
		{
			ratedDevices.push_back({ score, physicalDevice });
		}
	}

	if (ratedDevices.size() == 0)
	{
		std::cerr << "Error: No compatible physical device" << std::endl;
		return false;
	}

	std::sort(ratedDevices.begin(), ratedDevices.end()
		, [](const auto& inA, const auto& inB)
		{
			return inA.first < inB.first;
		});

	outPhysicalDevice = ratedDevices[0].second;
	return true;
}

bool VulkanDevice::createLogicalDevice(VkInstance inInstance, VkSurfaceKHR inSurface)
{
	queueFamilyIndices = findQueueFamilies(physicalDevice, inSurface);

	std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
	float queuePriority = 1.0f;
	
	std::set<uint32_t> uniqueQueueFamilies = queueFamilyIndices.getIndicesSet();
	for (uint32_t queueFamily : uniqueQueueFamilies)
	{
		VkDeviceQueueCreateInfo queueCreateInfo{};
		queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfo.queueFamilyIndex = queueFamily;
		queueCreateInfo.queueCount = 1;
		queueCreateInfo.pQueuePriorities = &queuePriority;
		queueCreateInfos.push_back(queueCreateInfo);
	}

	// 1. Check support during physical device selection
	VkPhysicalDeviceRobustness2FeaturesEXT robustness2Features = {};
	robustness2Features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT;
	robustness2Features.nullDescriptor = VK_TRUE;

	VkDeviceCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	createInfo.pNext = &robustness2Features;
	createInfo.queueCreateInfoCount = (uint32_t)queueCreateInfos.size();
	createInfo.pQueueCreateInfos = queueCreateInfos.data();
	createInfo.enabledExtensionCount = (uint32_t)deviceExtensions.size();
	createInfo.ppEnabledExtensionNames = deviceExtensions.data();

	VkPhysicalDeviceFeatures deviceFeatures{};
	deviceFeatures.samplerAnisotropy = VK_TRUE;
	createInfo.pEnabledFeatures = &deviceFeatures;

	VkResult result = vkCreateDevice(physicalDevice, &createInfo, nullptr, &device);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreateDevice failed" << std::endl;
		return false;
	}

	return true;
}