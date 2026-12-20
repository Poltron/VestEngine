#pragma once

#include <array>
#include <variant>
#include <vector>
#include <vulkan/vulkan.h>
#include <xxhash.h>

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

using DescriptorSetBindingData = std::variant<VkDescriptorBufferInfo, VkDescriptorImageInfo>;
using DescriptorSetBindingDatas = std::vector<DescriptorSetBindingData>;

struct DescriptorSetLayoutBinding
{
	uint32_t binding;
	EDescriptorType type;
	ShaderStageFlags stage;
	uint32_t descriptorCount;
	uint32_t dstArrayElement;

	bool operator==(const DescriptorSetLayoutBinding& inOther) const;
};

using DescriptorSetLayoutBindings = std::vector<DescriptorSetLayoutBinding>;

template<>
struct std::hash<DescriptorSetLayoutBindings>
{
	size_t operator()(const DescriptorSetLayoutBindings& inBindings) const
	{
		return XXH3_64bits(inBindings.data(), inBindings.size() * sizeof(DescriptorSetLayoutBinding));
	}
};

struct DescriptorSetKey
{
	uint32_t layoutHandle;
	uint32_t setHandle;

	bool operator==(const DescriptorSetKey& inOther) const;
};

template<>
struct std::hash<DescriptorSetKey>
{
	size_t operator()(const DescriptorSetKey& inKey) const
	{
		return XXH3_64bits(&inKey, sizeof(DescriptorSetKey));
	}
};

class VulkanDescriptorPool
{
	VkDevice device;
	VkDescriptorPool pool;

	std::vector<VkDescriptorSetLayout> layouts;
	std::unordered_map<DescriptorSetLayoutBindings, uint32_t> bindingsToLayout;
	std::vector<VkDescriptorSet> sets;
	std::unordered_map<DescriptorSetKey, uint32_t> layoutToDescriptorSets;

public:
	VkDescriptorPool getPool() { return pool; }
	VkDescriptorSet getDescriptorSet(uint32_t inHandle) const { return sets[inHandle]; }
	VkDescriptorSetLayout getDescriptorSetLayout(uint32_t inHandle) const { return layouts[inHandle]; }

	bool initialize(const VulkanDevice& inDevice, const std::vector<DescriptorPoolElement>& inPoolElements, uint32_t inMaxSets);
	void shutdown();

	uint32_t getOrCreateDescriptorSetLayout(const DescriptorSetLayoutBindings& inLayoutBindings);
	uint32_t createDescriptorSetLayout(const DescriptorSetLayoutBindings& inLayoutBindings);

	uint32_t getDescriptorSet(uint32_t inLayout, uint32_t inFrame);
	bool createDescriptorSets(VkDescriptorSetLayout inLayout
		, uint8_t inCount
		, std::vector<uint32_t>& outDescriptorSets);
	bool updateDescriptorSet(VulkanDevice& inDevice
		, VkDescriptorSet inDescriptorSet
		, const DescriptorSetLayoutBindings& inLayoutBindings
		, const DescriptorSetBindingDatas& inBindingDatas);
	void releaseDescriptorSet(uint32_t inCount, const VkDescriptorSet* inSets);

	static void createOrUpdateDescriptorSetBinding(DescriptorSetLayoutBindings& outBindings, EDescriptorType inType, uint32_t inBinding, EShaderStageFlagBits inStage, uint32_t inDescriptorCount = 1, uint32_t inDstArrayElement = 0);
};