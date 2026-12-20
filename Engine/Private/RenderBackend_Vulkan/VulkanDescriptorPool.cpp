#include "RenderBackend_Vulkan/VulkanDescriptorPool.h"

#include "Core/Allocators/LinearAllocator.h"
#include "RenderBackend_Vulkan/VulkanBuffer.h"
#include "RenderBackend_Vulkan/VulkanDevice.h"

namespace
{
	void createDescriptorSetLayoutBindings(const std::vector<DescriptorSetLayoutBinding>& inLayoutBindings
		, std::vector<VkDescriptorSetLayoutBinding>& outVkDescriptorSetLayoutBindings)
	{
		outVkDescriptorSetLayoutBindings.clear();

		for (const DescriptorSetLayoutBinding& descriptorSetLayoutBinding : inLayoutBindings)
		{
			VkDescriptorSetLayoutBinding layoutBinding{};
			layoutBinding.binding = descriptorSetLayoutBinding.binding;
			layoutBinding.descriptorCount = descriptorSetLayoutBinding.descriptorCount;
			layoutBinding.descriptorType = getDescriptorType(descriptorSetLayoutBinding.type);
			layoutBinding.stageFlags = shader::getVkShaderStageFlags(descriptorSetLayoutBinding.stage);
			layoutBinding.pImmutableSamplers = nullptr;

			outVkDescriptorSetLayoutBindings.push_back(layoutBinding);
		}
	}

	void createWriteDescriptorBuffer(const VkDescriptorBufferInfo* inBufferInfo, VkDescriptorSet inSet, const DescriptorSetLayoutBinding& inBinding, VkWriteDescriptorSet& outWriteDescriptorSet)
	{
		outWriteDescriptorSet.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		outWriteDescriptorSet.dstSet = inSet;
		outWriteDescriptorSet.dstBinding = inBinding.binding;
		outWriteDescriptorSet.dstArrayElement = inBinding.dstArrayElement;
		outWriteDescriptorSet.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
		outWriteDescriptorSet.descriptorCount = inBinding.descriptorCount;
		outWriteDescriptorSet.pBufferInfo = inBufferInfo;
	}

	void createWriteDescriptorSampler(const VkDescriptorImageInfo* inImageInfo, VkDescriptorSet inSet, const DescriptorSetLayoutBinding& inBinding, VkWriteDescriptorSet& outWriteDescriptorSet)
	{
		outWriteDescriptorSet.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		outWriteDescriptorSet.dstSet = inSet;
		outWriteDescriptorSet.dstBinding = inBinding.binding;
		outWriteDescriptorSet.dstArrayElement = inBinding.dstArrayElement;
		outWriteDescriptorSet.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
		outWriteDescriptorSet.descriptorCount = inBinding.descriptorCount;
		outWriteDescriptorSet.pImageInfo = inImageInfo;
	}

	void createWriteDescriptorImages(const VkDescriptorImageInfo* inImageInfo, VkDescriptorSet inSet, const DescriptorSetLayoutBinding& inBinding, VkWriteDescriptorSet& outWriteDescriptorSet)
	{
		outWriteDescriptorSet.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		outWriteDescriptorSet.dstSet = inSet;
		outWriteDescriptorSet.dstBinding = inBinding.binding;
		outWriteDescriptorSet.dstArrayElement = inBinding.dstArrayElement;
		outWriteDescriptorSet.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
		outWriteDescriptorSet.descriptorCount = inBinding.descriptorCount;
		outWriteDescriptorSet.pImageInfo = inImageInfo;
	}
}

bool DescriptorSetLayoutBinding::operator==(const DescriptorSetLayoutBinding& inOther) const
{
	return binding == inOther.binding
		&& descriptorCount == inOther.descriptorCount
		&& dstArrayElement == inOther.dstArrayElement
		&& stage == inOther.stage
		&& type == inOther.type;
}

bool DescriptorSetKey::operator==(const DescriptorSetKey& inOther) const
{
	return layoutHandle == inOther.layoutHandle
		&& setHandle == inOther.setHandle;
}

bool VulkanDescriptorPool::initialize(const VulkanDevice& inDevice, const std::vector<DescriptorPoolElement>& inPoolElements, uint32_t inMaxSets)
{
	device = inDevice.getDevice();

	std::vector<VkDescriptorPoolSize> poolSizes;
	for (size_t i = 0; i < inPoolElements.size(); ++i)
	{
		const auto& poolElement = inPoolElements[i];

		VkDescriptorPoolSize poolSize;
		poolSize.type = getDescriptorType(poolElement.type);
		poolSize.descriptorCount = poolElement.count;
		poolSizes.push_back(poolSize);
	}

	VkDescriptorPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	poolInfo.poolSizeCount = (uint32_t)poolSizes.size();
	poolInfo.pPoolSizes = poolSizes.data();
	poolInfo.maxSets = inMaxSets;
	VkResult result = vkCreateDescriptorPool(inDevice.getDevice(), &poolInfo, nullptr, &pool);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreateDescriptorPool failed" << std::endl;
		return false;
	}

	sets.reserve(inMaxSets);

	return true;
}

void VulkanDescriptorPool::shutdown()
{
	vkDestroyDescriptorPool(device, pool, nullptr);
}

uint32_t VulkanDescriptorPool::getOrCreateDescriptorSetLayout(const DescriptorSetLayoutBindings& inLayoutBindings)
{
	auto foundIt = bindingsToLayout.find(inLayoutBindings);
	if (foundIt != bindingsToLayout.end())
	{
		return foundIt->second;
	}

	return createDescriptorSetLayout(inLayoutBindings);
}

uint32_t VulkanDescriptorPool::createDescriptorSetLayout(const DescriptorSetLayoutBindings& inLayoutBindings)
{
	std::vector<VkDescriptorSetLayoutBinding> vkDescriptorSetLayoutBindings;
	createDescriptorSetLayoutBindings(inLayoutBindings, vkDescriptorSetLayoutBindings);

	VkDescriptorSetLayoutCreateInfo layoutInfo{};
	layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	layoutInfo.bindingCount = (uint32_t)vkDescriptorSetLayoutBindings.size();
	layoutInfo.pBindings = vkDescriptorSetLayoutBindings.data();
	
	VkDescriptorSetLayout layout = VK_NULL_HANDLE;
	VkResult result = vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &layout);
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkCreateDescriptorSetLayout failed" << std::endl;
		return UINT32_MAX;
	}

	uint32_t index = (uint32_t)layouts.size();
	layouts.push_back(layout);
	bindingsToLayout.insert({ inLayoutBindings,  index});
	return index;
}

uint32_t VulkanDescriptorPool::getDescriptorSet(uint32_t inLayout, uint32_t inFrame)
{
	DescriptorSetKey key = { inLayout, inFrame };
	auto existing = layoutToDescriptorSets.find(key);
	if (existing != layoutToDescriptorSets.end())
	{
		return existing->second;
	}
	return UINT32_MAX;
}

bool VulkanDescriptorPool::createDescriptorSets(VkDescriptorSetLayout inLayout
	, uint8_t inCount
	, std::vector<uint32_t>& outDescriptorSetHandles)
{
	std::vector<VkDescriptorSetLayout> descriptorSetLayouts(inCount, inLayout);

	VkDescriptorSetAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	allocInfo.descriptorPool = pool;
	allocInfo.descriptorSetCount = inCount;
	allocInfo.pSetLayouts = descriptorSetLayouts.data();
	
	uint32_t previousSize = (uint32_t)sets.size();
	sets.resize(previousSize + inCount);
	VkResult result = vkAllocateDescriptorSets(device, &allocInfo, sets.data());
	if (result != VK_SUCCESS)
	{
		std::cerr << "Error: vkAllocateDescriptorSets failed" << std::endl;
		sets.resize(previousSize);
		return false;
	}

	outDescriptorSetHandles.resize(inCount);
	for (uint32_t i = 0; i < inCount; ++i)
	{
		outDescriptorSetHandles[i] = previousSize + i;
	}

	return true;
}

bool VulkanDescriptorPool::updateDescriptorSet(VulkanDevice& inDevice
	, VkDescriptorSet inDescriptorSet
	, const DescriptorSetLayoutBindings& inLayoutBindings
	, const DescriptorSetBindingDatas& inBindingDatas)
{
	size_t bindingInfoSize = sizeof(DescriptorSetBindingData);
	LinearAllocator bindingInfos;
	bindingInfos.reserve(inBindingDatas.size() * bindingInfoSize);

	std::vector<VkWriteDescriptorSet> writeDescriptors(inLayoutBindings.size());
	for (uint32_t i = 0; i < inLayoutBindings.size(); ++i)
	{
		const DescriptorSetLayoutBinding& layoutBinding = inLayoutBindings[i];

		switch (layoutBinding.type)
		{
		case EDescriptorType::UNIFORM_BUFFER:
		case EDescriptorType::UNIFORM_BUFFER_DYNAMIC:
		{
			const VkDescriptorBufferInfo& info = std::get<VkDescriptorBufferInfo>(inBindingDatas[i]);
			createWriteDescriptorBuffer(&info
				, inDescriptorSet
				, layoutBinding
				, writeDescriptors[i]);

			break;
		}
		case EDescriptorType::SAMPLER:
		{
			const VkDescriptorImageInfo& info = std::get<VkDescriptorImageInfo>(inBindingDatas[i]);
			createWriteDescriptorSampler(&info
				, inDescriptorSet
				, layoutBinding
				, writeDescriptors[i]);
			break;
		}
		case EDescriptorType::IMAGE:
		{
			const VkDescriptorImageInfo& info = std::get<VkDescriptorImageInfo>(inBindingDatas[i]);
			createWriteDescriptorImages(&info
				, inDescriptorSet
				, layoutBinding
				, writeDescriptors[i]);
			break;
		}
		}

		vkUpdateDescriptorSets(device, (uint32_t)writeDescriptors.size(), writeDescriptors.data(), 0, nullptr);
	}

	return true;
}

void VulkanDescriptorPool::releaseDescriptorSet(uint32_t inCount, const VkDescriptorSet* inSets)
{
	vkFreeDescriptorSets(device, pool, inCount, inSets);
}

void VulkanDescriptorPool::createOrUpdateDescriptorSetBinding(DescriptorSetLayoutBindings& outBindings, EDescriptorType inType, uint32_t inBinding, EShaderStageFlagBits inStage, uint32_t inDescriptorCount, uint32_t inDstArrayElement)
{
	for (DescriptorSetLayoutBinding& binding : outBindings)
	{
		if (binding.binding == inBinding)
		{
			if (binding.type != inType
				|| binding.descriptorCount != inDescriptorCount
				|| binding.dstArrayElement != binding.dstArrayElement)
			{
				std::cerr << "Error: Tried to update incompatible DescriptorSetBinding ( " << binding.binding << " / " << (uint8_t)binding.type << " )" << std::endl;
				return;
			}

			binding.stage |= inStage;
			return;
		}
	}

	DescriptorSetLayoutBinding binding;
	binding.binding = inBinding;
	binding.type = inType;
	binding.stage = inStage;
	binding.dstArrayElement = inDstArrayElement;
	binding.descriptorCount = inDescriptorCount;
	outBindings.push_back(binding);
}