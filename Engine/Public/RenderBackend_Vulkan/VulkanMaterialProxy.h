#pragma once

#include "Core/ResourceHandle.h"
#include "Render/GPUHandle.h"

class VulkanMaterialProxy
{
	ResourceHandle materialInstance;

	BufferHandle materialBufferHandle;
	uint32_t materialDescriptorSetHandle;
	uint32_t textureDescriptorSetHandle;
	bool bDirty;

public:
	ResourceHandle getMaterialInstance() const { return materialInstance; }
	BufferHandle getMaterialBufferHandle() const { return materialBufferHandle; }
	uint32_t getMaterialDescriptorSetHandle() const { return materialDescriptorSetHandle; }
	uint32_t getTextureDescriptorSetHandle() const { return textureDescriptorSetHandle; }
	bool isDirty() const { return bDirty; }

	VulkanMaterialProxy() = delete;
	VulkanMaterialProxy(ResourceHandle inMatInstanceHandle, void* inMaterialData, uint32_t inMaterialDataSize);
	~VulkanMaterialProxy();

	VulkanMaterialProxy(const VulkanMaterialProxy& inOther) = delete;
	VulkanMaterialProxy& operator=(const VulkanMaterialProxy& inOther) = delete;

	VulkanMaterialProxy(VulkanMaterialProxy&& inOther) noexcept;
	VulkanMaterialProxy& operator=(VulkanMaterialProxy&& inOther) noexcept;

	void setDirty() { bDirty = true; }
	void updateData();
};