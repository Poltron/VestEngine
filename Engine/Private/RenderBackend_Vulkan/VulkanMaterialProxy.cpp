#include "Render/Resources/MaterialProxy.h"

#include "Core/Engine.h"
#include "Core/ResourcesManager.h"
#include "Render/Renderer.h"
#include "RenderBackend/RenderBackend.h"
#include "RenderBackend_Vulkan/VulkanDevice.h"

namespace
{
	BufferHandle getParameterBufferHandle(GPUProxyHandle inProxyHandle, ResourceHandle inMaterialHandle, std::string_view inName)
	{
		MaterialProxy& proxy = render::getRenderer()->getMaterialProxy(inProxyHandle);
		BufferHandle handle = proxy.getMaterialBufferHandle();

		const Material* material = engine::getResources()->getMaterial(inMaterialHandle);
		//handle.offset += material->getParameters().getParameterOffset(inName);

		return handle;
	}
}

VulkanMaterialProxy::VulkanMaterialProxy(const Material& inMaterial, ResourceHandle inMatInstanceHandle, void* inData, uint32_t inSize)
	: materialInstance(inMatInstanceHandle)
{
	uint32_t shaderProgram = render::getDevice()->compileShaderProgram({ inMaterial.getVertex(), inMaterial.getFragment() });
	
	// todo: after this, i should have all descriptor sets + data handles
	render::getDevice()->createMaterialData(inData, inSize);

	materialBufferHandle = render::getDevice()->reserveMaterialBuffer(inData, inSize);
	materialDescriptorSetHandle = render::getDevice()->getMaterialDescriptorSet(/*liste des bindings*/);
	//materialDescriptorSetHandle = render::getRenderBackend()->getDevice().getMaterialInstanceCompatibleDescriptorSet();
	textureDescriptorSetHandle = 0; // todo
}

VulkanMaterialProxy::~VulkanMaterialProxy()
{
	// todo : remove material data in buffer, ...
	// or let the destroy method do it and let proxy be a POD struct ?
	// dont know :)
}

VulkanMaterialProxy::VulkanMaterialProxy(VulkanMaterialProxy&& inOther) noexcept
	: materialInstance(inOther.materialInstance)
	, materialBufferHandle(inOther.materialBufferHandle)
	, materialDescriptorSetHandle(inOther.materialDescriptorSetHandle)
	, textureDescriptorSetHandle(inOther.textureDescriptorSetHandle)
{
	inOther.materialInstance = materialInstance;
	inOther.materialBufferHandle = BufferHandle::invalid;
	inOther.materialDescriptorSetHandle = 0;
	inOther.textureDescriptorSetHandle = 0;
}

VulkanMaterialProxy& VulkanMaterialProxy::operator=(VulkanMaterialProxy&& inOther) noexcept
{
	if (this == &inOther)
	{
		materialInstance = inOther.materialInstance;
		materialBufferHandle = inOther.materialBufferHandle;
		materialDescriptorSetHandle = inOther.materialDescriptorSetHandle;
		textureDescriptorSetHandle = inOther.textureDescriptorSetHandle;

		inOther.materialInstance = materialInstance;
		inOther.materialBufferHandle = BufferHandle::invalid;
		inOther.materialDescriptorSetHandle = 0;
		inOther.textureDescriptorSetHandle = 0;
	}

	return *this;
}