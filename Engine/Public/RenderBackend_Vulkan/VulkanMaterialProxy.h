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

	std::array<uint32_t, FRAME_COUNT> frameDescriptorSetHandles;
	uint32_t textureDescriptorSetHandle;
	std::array<uint32_t, FRAME_COUNT> materialDescriptorSetHandles;

	std::array<BufferHandle, FRAME_COUNT> materialData;

	uint8_t bDirtyFrames;

public:
	ResourceHandle getMaterialInstance() const { return materialInstance; }
	uint8_t isDirty() const { return bDirtyFrames > 0; }

	uint32_t getShaderProgram() const { return shaderProgram; }
	uint32_t getFrameDescriptorSetHandle(uint32_t inFrame) const { return frameDescriptorSetHandles[inFrame]; }
	uint32_t getTextureDescriptorSetHandle() const { return textureDescriptorSetHandle; }
	uint32_t getMaterialDescriptorSetHandle(uint32_t inFrame) const { return materialDescriptorSetHandles[inFrame]; }
	BufferHandle getMaterialData(uint32_t inFrame) const { return materialData[inFrame]; }
	
	VulkanMaterialProxy() = delete;
	VulkanMaterialProxy(const Material& inMaterial, ResourceHandle inMatInstanceHandle, void* inData, uint32_t inSize);
	~VulkanMaterialProxy();

	VulkanMaterialProxy(const VulkanMaterialProxy& inOther) = delete;
	VulkanMaterialProxy& operator=(const VulkanMaterialProxy& inOther) = delete;

	VulkanMaterialProxy(VulkanMaterialProxy&& inOther) noexcept;
	VulkanMaterialProxy& operator=(VulkanMaterialProxy&& inOther) noexcept;

	void setDirty() { bDirtyFrames = FRAME_COUNT; }
	void updateData();
};