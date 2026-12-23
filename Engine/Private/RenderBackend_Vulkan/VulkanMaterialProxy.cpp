#include "Render/Resources/MaterialProxy.h"

#include "Core/Engine.h"
#include "Core/ResourcesManager.h"
#include "Render/Renderer.h"
#include "RenderBackend/RenderBackend.h"
#include "RenderBackend_Vulkan/VulkanDevice.h"

VulkanMaterialProxy::VulkanMaterialProxy(ResourceHandle inMatInstanceHandle, uint32_t inShaderProgram)
	: materialInstance(inMatInstanceHandle), shaderProgram(inShaderProgram), bDirty(true)
{
	render::getDevice()->setupMaterial(inShaderProgram
		, frameDescriptorSetHandles
		, textureDescriptorSetHandle
		, materialDescriptorSetHandle);
}

VulkanMaterialProxy::~VulkanMaterialProxy()
{
	// todo : remove material data in buffer, ...
	// or let the destroy method do it and let proxy be a POD struct ?
	// dont know :)
}

VulkanMaterialProxy::VulkanMaterialProxy(VulkanMaterialProxy&& inOther) noexcept
	: materialInstance(inOther.materialInstance)
	, frameDescriptorSetHandles(inOther.frameDescriptorSetHandles)
	, materialDescriptorSetHandle(inOther.materialDescriptorSetHandle)
	, textureDescriptorSetHandle(inOther.textureDescriptorSetHandle)
	, shaderProgram(inOther.shaderProgram)
	, bDirty(inOther.bDirty)
{
	inOther.materialInstance = materialInstance;
	inOther.frameDescriptorSetHandles = { UINT32_MAX, UINT32_MAX };
	inOther.materialDescriptorSetHandle = 0;
	inOther.textureDescriptorSetHandle = 0;
	inOther.shaderProgram = UINT32_MAX;
	inOther.bDirty = false;
}

VulkanMaterialProxy& VulkanMaterialProxy::operator=(VulkanMaterialProxy&& inOther) noexcept
{
	if (this == &inOther)
	{
		materialInstance = inOther.materialInstance;
		frameDescriptorSetHandles = inOther.frameDescriptorSetHandles;
		materialDescriptorSetHandle = inOther.materialDescriptorSetHandle;
		textureDescriptorSetHandle = inOther.textureDescriptorSetHandle;
		shaderProgram = inOther.shaderProgram;
		bDirty = inOther.bDirty;

		inOther.materialInstance = materialInstance;
		inOther.frameDescriptorSetHandles = { UINT32_MAX, UINT32_MAX };
		inOther.textureDescriptorSetHandle = 0;
		inOther.materialDescriptorSetHandle = 0;
		inOther.shaderProgram = UINT32_MAX;
		inOther.bDirty = false;
	}

	return *this;
}

void VulkanMaterialProxy::updateData()
{
	void* data;
	uint32_t size;
	engine::getResources()->getMaterialInstance(materialInstance)->getData(data, size);
	materialData = render::getDevice()->pushMaterialData(data, size);
}