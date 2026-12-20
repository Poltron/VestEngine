#pragma once

#include <array>

#include "Core/ResourceHandle.h"
#include "Render/GPUHandle.h"
#include "RenderBackend_Vulkan/VulkanConfig.h"

class Material;

class VulkanMaterialProxy
{
	ResourceHandle materialInstance;

	uint32_t shaderProgram;
	BufferHandle materialData;

	std::array<uint32_t, FRAME_COUNT> frameDescriptorSetHandles;
	uint32_t textureDescriptorSetHandle;
	uint32_t materialDescriptorSetHandle;

	bool bDirty;

public:
	ResourceHandle getMaterialInstance() const { return materialInstance; }
	bool isDirty() const { return bDirty; }

	uint32_t getShaderProgram() const { return shaderProgram; }
	BufferHandle getMaterialData() const { return materialData; }

	uint32_t getFrameDescriptorSetHandle(uint32_t inFrame) const { return frameDescriptorSetHandles[inFrame]; }
	uint32_t getTextureDescriptorSetHandle() const { return textureDescriptorSetHandle; }
	uint32_t getMaterialDescriptorSetHandle() const { return materialDescriptorSetHandle; }
	
	VulkanMaterialProxy() = delete;
	VulkanMaterialProxy(const Material& inMaterial, ResourceHandle inMatInstanceHandle, void* inData, uint32_t inSize);
	~VulkanMaterialProxy();

	VulkanMaterialProxy(const VulkanMaterialProxy& inOther) = delete;
	VulkanMaterialProxy& operator=(const VulkanMaterialProxy& inOther) = delete;

	VulkanMaterialProxy(VulkanMaterialProxy&& inOther) noexcept;
	VulkanMaterialProxy& operator=(VulkanMaterialProxy&& inOther) noexcept;

	void setDirty() { bDirty = true; }
	void updateData();
};