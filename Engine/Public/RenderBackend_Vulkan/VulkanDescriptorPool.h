#pragma once

#include <array>
#include <vector>
#include <vulkan/vulkan.h>

#include "Render/GPUHandle.h"
#include "RenderBackend_Vulkan/VulkanShaderHelper.h"
#include "RenderBackend_Vulkan/VulkanConfig.h"

class VulkanDevice;

enum class EDescriptorType : uint8_t
{
	UNIFORM_BUFFER,
	UNIFORM_BUFFER_DYNAMIC,
	SAMPLER,
	TEXTURE
};

inline VkDescriptorType getDescriptorType(EDescriptorType inDescriptorType)
{
	switch (inDescriptorType)
	{
	case EDescriptorType::UNIFORM_BUFFER:
		return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		break;
	case EDescriptorType::UNIFORM_BUFFER_DYNAMIC:
		return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
		break;
	case EDescriptorType::SAMPLER:
		return VK_DESCRIPTOR_TYPE_SAMPLER;
		break;
	case EDescriptorType::TEXTURE:
		return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		break;
	}

	ensure(false);
	return VK_DESCRIPTOR_TYPE_MAX_ENUM;
}

struct DescriptorPoolElement
{
	EDescriptorType type;
	uint32_t count;
};

enum class EDescriptorSet : uint8_t
{
	FRAME = 0,
	TEXTURE,
	MATERIAL,
	MAX
};

struct DescriptorSetLayoutElement
{
	uint32_t binding;
	EDescriptorType type;
	ShaderStageFlags stage;
	// todo: fix this, currently a hack for when we need multiple descriptor sets
	// ( like for frame buffers ) and its buffer ID just increments with descriptor count
	bool bPerFrame; 
	uint32_t descriptorCount;
	uint32_t dstArrayElement;
	uint64_t data1;
	uint64_t data2;
};

//struct DescriptorSetLayoutElementBufferValue
//{
//	GPUAllocHandle bufferHandle = GPUAllocHandle::invalid;
//	VkDeviceSize dataSize;
//};
//
//struct DescriptorSetLayoutElementTextureValue
//{
//	std::array<GPUAllocHandle, renderConfig::getTextureArraySize()> imageHandles;
//
//	DescriptorSetLayoutElementTextureValue()
//		: imageHandles({ GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid
//			, GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid
//			, GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid
//			, GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid, GPUAllocHandle::invalid })
//	{}
//};
//
//struct DescriptorSetLayoutElementSamplerValue
//{
//	VkSampler sampler;
//};
//
//struct DescriptorSetLayoutElementValues
//{
//	std::vector<DescriptorSetLayoutElementBufferValue> buffers;
//	std::vector<DescriptorSetLayoutElementTextureValue> textures;
//	std::vector<DescriptorSetLayoutElementSamplerValue> samplers;
//
//	DescriptorSetLayoutElementValues(uint32_t inElementCount, uint32_t inDescriptorCount)
//	{
//		buffers.resize(inElementCount * inDescriptorCount);
//		textures.resize(inElementCount * inDescriptorCount);
//		samplers.resize(inElementCount * inDescriptorCount);
//	}
//};

class VulkanDescriptorPool
{
	VkDevice device;
	VkDescriptorPool pool;

	std::vector<VkDescriptorSet> sets;

public:
	VkDescriptorPool getPool() { return pool; }

	bool initialize(const VulkanDevice& inDevice, const std::vector<DescriptorPoolElement>& inPoolElements, uint32_t inMaxSets);
	void shutdown();

	bool createDescriptorSetLayout(const std::vector<DescriptorSetLayoutElement>& inLayoutElements
		, VkDescriptorSetLayout& outDescriptorSetLayout);
	bool createDescriptorSets(VulkanDevice& inDevice
		, uint8_t inCount
		, const std::vector<DescriptorSetLayoutElement>& inLayoutElements
		, VkDescriptorSetLayout inLayout
		, std::vector<VkDescriptorSet>& outDescriptorSets);
	void releaseDescriptorSet(uint32_t inCount, const VkDescriptorSet* inSets);
	
	static void appendFrameDescriptorSetLayoutElement(uint32_t inBinding, EShaderStageFlagBits inStage, uint64_t inBufferId, uint32_t inDataSize, uint32_t inFrameCount, std::vector<DescriptorSetLayoutElement>& outLayoutElements);
	static std::vector<DescriptorSetLayoutElement> getTexturesDescriptorSetLayoutElements(EShaderStageFlagBits inStage, uint32_t inTextureCount, VkSampler inSampler);
};