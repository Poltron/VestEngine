#pragma once

#include <array>
#include <variant>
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
	IMAGE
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
	case EDescriptorType::IMAGE:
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

using DescriptorSetBindingData = std::variant<VkDescriptorBufferInfo, VkDescriptorImageInfo>;
using DescriptorSetBindingDatas = std::vector<DescriptorSetBindingData>;

struct DescriptorSetLayoutBinding
{
	uint32_t binding;
	EDescriptorType type;
	ShaderStageFlags stage;
	uint32_t descriptorCount;
	uint32_t dstArrayElement;
};
using DescriptorSetLayoutBindings = std::vector<DescriptorSetLayoutBinding>;

class VulkanDescriptorPool
{
	VkDevice device;
	VkDescriptorPool pool;

	std::unordered_map<DescriptorSetLayoutBindings, VkDescriptorSetLayout> layouts;
	std::vector<VkDescriptorSet> sets;

public:
	VkDescriptorPool getPool() { return pool; }

	bool initialize(const VulkanDevice& inDevice, const std::vector<DescriptorPoolElement>& inPoolElements, uint32_t inMaxSets);
	void shutdown();

	VkDescriptorSetLayout getOrCreateDescriptorSetLayout(const DescriptorSetLayoutBindings& inLayoutBindings);
	VkDescriptorSetLayout createDescriptorSetLayout(const DescriptorSetLayoutBindings& inLayoutBindings);
	bool createDescriptorSets(VkDescriptorSetLayout inLayout
		, const DescriptorSetLayoutBindings& inLayoutBindings
		, uint8_t inCount
		, std::vector<VkDescriptorSet>& outDescriptorSets);
	bool updateDescriptorSet(VulkanDevice& inDevice
		, VkDescriptorSet inDescriptorSet
		, const DescriptorSetLayoutBindings& inLayoutBindings
		, const DescriptorSetBindingDatas& inBindingDatas);
	void releaseDescriptorSet(uint32_t inCount, const VkDescriptorSet* inSets);

	static void createOrUpdateDescriptorSetBinding(DescriptorSetLayoutBindings& outBindings, EDescriptorType inType, uint32_t inBinding, EShaderStageFlagBits inStage, uint32_t inDescriptorCount = 1, uint32_t inDstArrayElement = 0);
	//static void appendFrameDescriptorSetLayoutBinding(uint32_t inBinding, EShaderStageFlagBits inStage, uint64_t inBufferId, uint32_t inDataSize, uint32_t inFrameCount, std::vector<DescriptorSetLayoutBinding>& outLayoutBindings);
	//static DescriptorSetLayoutBindings getTexturesDescriptorSetLayoutBindings(EShaderStageFlagBits inStage, uint32_t inTextureCount, VkSampler inSampler);
};