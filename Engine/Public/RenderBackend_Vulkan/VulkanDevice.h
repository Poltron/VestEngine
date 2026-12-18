#pragma once

#include <optional>
#include <set>
#include <vector>
#include <vulkan/vulkan.h>

#include "Core/ResourceHandle.h"
#include "Core/Resources/Material.h"
#include "Render/GPUHandle.h"
#include "Render/Resources/MaterialProxy.h"
#include "RenderBackend/RHIDevice.h"
#include "RenderBackend_Vulkan/VulkanCommandQueue.h"
#include "RenderBackend_Vulkan/VulkanDescriptorPool.h"
#include "RenderBackend_Vulkan/VulkanGeometryRenderPass.h"
#include "RenderBackend_Vulkan/VulkanPipeline.h"

class VulkanBuffer;
class VulkanImage;
class VulkanInstance;

struct VulkanFrame
{
	VkCommandBuffer graphicsCommandBuffer;
	VulkanBuffer* frameBuffer;
	VulkanBuffer* materialBuffer;
	VkSemaphore imageAvailable;
	VkSemaphore renderFinished;
	VkFence inFlight;
};

enum class EQueueFamily : uint8_t
{
	GRAPHICS = 0,
	PRESENT,
	TRANSFER,
	COUNT
};

struct QueueFamilyIndices
{
	std::optional<uint32_t> graphicsFamily;
	std::optional<uint32_t> presentFamily;
	std::optional<uint32_t> transferFamily;

	bool isComplete() const
	{
		return graphicsFamily.has_value()
			&& presentFamily.has_value()
			&& transferFamily.has_value();
	}

	std::set<uint32_t> getIndicesSet() const
	{ 
		return std::set<uint32_t>({ graphicsFamily.value(), presentFamily.value(), transferFamily.value() });
	}
};

class VulkanDevice : public RHIDevice
{
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	VkDevice device = VK_NULL_HANDLE;

	QueueFamilyIndices queueFamilyIndices;
	std::vector<VulkanCommandQueue> commandQueues;
	
	VulkanDescriptorPool descriptorPool;

	VkSampler sampler;
	std::vector<VulkanBuffer> buffers;
	std::vector<VulkanImage> images;

	uint32_t minUniformBufferOffsetAlignment;
	uint32_t maxUniformBufferRange;

	std::vector<GPUAllocHandle> frameDataBuffers;
	std::vector<VkDescriptorSet> frameDataBufferDescriptorSets;
	std::vector<GPUAllocHandle> materialDataBuffers;
	std::vector<VkDescriptorSet> materialDataBufferDescriptorSets;

	uint8_t nextTextureAvailableSlot;
	std::vector<VkDescriptorSet> textureDescriptorSets;

	std::vector<ShaderProgram> shaderPrograms;
	std::vector<Shader> shaders;
	std::vector<VulkanPipeline> pipelines;

	VulkanGeometryRenderPass geometryRenderPass;

public:
	VkPhysicalDevice getPhysicalDevice() const { return physicalDevice; }
	VkDevice getDevice() const { return device; }
	const QueueFamilyIndices& getQueueFamilyIndices() const { return queueFamilyIndices; }
	VulkanDescriptorPool getDescriptorPool() const { return descriptorPool; }
	
	VulkanCommandQueue& getGraphicsCommandQueue() { return commandQueues[(uint8_t)EQueueFamily::GRAPHICS]; }
	VulkanCommandQueue& getPresentVulkanCommandQueue() { return commandQueues[(uint8_t)EQueueFamily::PRESENT]; }
	VulkanCommandQueue& getTransferCommandQueue() { return commandQueues[(uint8_t)EQueueFamily::TRANSFER]; }

	//const std::vector<GPUAllocHandle>& getFrameBufferHandles() const { return frameDataBuffers; }
	GPUAllocHandle getFrameBufferHandle(uint32_t inFrame) const { return frameDataBuffers[inFrame]; }
	GPUAllocHandle getMaterialBufferHandle(uint32_t inFrame) const { return materialDataBuffers[inFrame]; }
	
	//VkDescriptorSet getFrameBufferDescriptorSet(uint32_t inFrame) const { return frameDataBufferDescriptorSets[inFrame]; }
	//VkDescriptorSet getTextureDescriptorSet(uint32_t inHandle) const { return textureDescriptorSets[inHandle]; }
	//VkDescriptorSet getMaterialBufferDescriptorSet(uint32_t inHandle, uint32_t inFrame) const { return materialDataBufferDescriptorSets[inHandle + inFrame]; }

	const ShaderProgram& getShaderProgram(uint32_t inHandle) const { return shaderPrograms[inHandle]; }
	const Shader& getShader(uint32_t inHandle) const { return shaders[inHandle]; }
	const VulkanPipeline& getPipeline(uint32_t inHandle) const { return pipelines[inHandle]; }

	const VulkanGeometryRenderPass& getGeometryPass() const { return geometryRenderPass; }

public:
	bool initialize(const VulkanInstance& inInstance, VkSurfaceKHR inSurface);
	void shutdown();

	// start: RHIDevice interface
	virtual GPUAllocHandle createImage(const uint8_t* inData, size_t inWidth, size_t inHeight, size_t inNrChannels) override;
	virtual void destroyImage(GPUAllocHandle inHandle) override;

	virtual GPUAllocHandle createAndFillBuffer(size_t inSize, void* inData, EBufferType inType) override;
	virtual void destroyBuffer(GPUAllocHandle inHandle) override;

	virtual uint32_t compileShaderProgram(std::array<std::string_view, 2> inShaders) override;

	virtual BufferHandle reserveMaterialBuffer(void* inData, uint32_t inSize) override;
	// end 

	// resources
	//
	GPUAllocHandle createBuffer(VkDeviceSize inSize, VkBufferUsageFlags inUsage, const std::vector<uint32_t>& inQueueIndices, VkMemoryPropertyFlags inProperties);
	VulkanBuffer& getBuffer(GPUAllocHandle inHandle);
	const VulkanBuffer& getBuffer(GPUAllocHandle inHandle) const;

	GPUAllocHandle createImage(uint32_t inWidth, uint32_t inHeight, VkFormat inFormat, VkImageTiling inTiling, VkImageUsageFlags inUsage, const std::vector<uint32_t>& inQueueIndices, VkMemoryPropertyFlags inProperties);
	VulkanImage& getImage(GPUAllocHandle inHandle);
	const VulkanImage& getImage(GPUAllocHandle inHandle) const;

	uint32_t findShader(std::string_view inPath) const;
	uint32_t compileShader(std::string_view inPath, EShaderStageFlagBits inShaderStage);

	uint32_t findPipeline(size_t inHash);
	uint32_t createPipeline(const PipelineDesc& inDesc);

	void freeRenderPasses();
	void initializeRenderPasses(const VulkanSwapchain& inSwapchain);

	// rendering data, descriptor sets
	//
	void resetFrameData(uint32_t inFrameId);
	BufferHandle pushFrameData(void* inData, uint32_t inSize, VulkanBuffer& inBuffer);

	//
	uint32_t addTexture(ResourceHandle inTexture);
	uint8_t getAvailableTextureSlot();

	//
	BufferHandle pushMaterialData(void* inData, uint32_t inSize);
	const uint8_t* getMaterialInstanceBuffer(BufferHandle inHandle) const;

private:
	static QueueFamilyIndices findQueueFamilies(VkPhysicalDevice inDevice, VkSurfaceKHR inSurface);
	static bool findMemoryType(VkPhysicalDevice inPhysicalDevice, uint32_t inTypeFilter, VkMemoryPropertyFlags inProperties, uint32_t& outMemoryType);

	bool checkDeviceExtensionSupport(VkPhysicalDevice inPhysicalDevice);
	int ratePhysicalDevice(VkPhysicalDevice inPhysicalDevice, VkSurfaceKHR inSurface);
	bool pickPhysicalDevice(VkInstance inInstance, VkSurfaceKHR inSurface, VkPhysicalDevice& outPhysicalDevice);
	bool createLogicalDevice(VkInstance inInstance, VkSurfaceKHR inSurface);
	void createCommandQueues(const QueueFamilyIndices& inQueueFamilyIndices);
	bool createUniformBuffers(uint8_t inCount
		, VkDeviceSize inBufferSize
		, std::vector<GPUAllocHandle>& outBufferHandles);
	bool createTextureSampler();
	bool createTextureData(VkDescriptorSetLayout& outLayout, VkDescriptorSet& outDescriptorSet);
};