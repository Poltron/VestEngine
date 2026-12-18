#include "Core/Resources/MaterialInstance.h"

#include "Core/Resources/Material.h"
#include "Render/Renderer.h"
#include "Render/Resources/MaterialProxy.h"

MaterialInstance::MaterialInstance(const Material* inParent, ResourceHandle inParentHandle)
	: parentHandle(inParentHandle)
{
	parameters = inParent->getParameters();
	// todo: compute size from parameters
	proxyHandle = render::getRenderer()->createMaterialProxy(*inParent, inParentHandle, nullptr, 0);
}

MaterialInstance::~MaterialInstance()
{
	render::getRenderer()->destroyMaterialProxy(proxyHandle);
}

MaterialInstance::MaterialInstance(MaterialInstance&& inOther) noexcept
	: parentHandle(inOther.parentHandle), proxyHandle(inOther.proxyHandle)
{
	inOther.parentHandle = ResourceHandle::invalid;
	inOther.proxyHandle = GPUProxyHandle::invalid;
}

MaterialInstance& MaterialInstance::operator=(MaterialInstance&& inOther) noexcept
{
	if (this == &inOther)
	{
		parentHandle = inOther.parentHandle;
		proxyHandle = inOther.proxyHandle;

		inOther.parentHandle = ResourceHandle::invalid;
		inOther.proxyHandle = GPUProxyHandle::invalid;
	}

	return *this;
}

void MaterialInstance::set(std::string_view inName, const MaterialParameter& inValue)
{
	parameters.insert({ inName.data(), inValue });
	render::getRenderer()->getMaterialProxy(proxyHandle).setDirty();
}

//uint32_t MaterialInstance::getUint(std::string_view inName) const
//{
//	MaterialProxy& proxy = render::getRenderer()->getMaterialProxy(proxyHandle);
//	const Material* material = engine::getResources()->getMaterial(parentHandle);
//	const uint8_t* materialBuffer = render::getDevice().getMaterialInstanceBuffer(proxy.getMaterialBufferHandle());
//	return material->getShaderParameters().getUint(inName, materialBuffer);
//}
//
//glm::vec4 MaterialInstance::getVec4(std::string_view inName) const
//{
//	MaterialProxy& proxy = render::getRenderer()->getMaterialProxy(proxyHandle);
//	const Material* material = engine::getResources()->getMaterial(parentHandle);
//	const uint8_t* materialBuffer = render::getDevice().getMaterialInstanceBuffer(proxy.getMaterialBufferHandle());
//	return material->getShaderParameters().getVec4(inName, materialBuffer);
//}

//void MaterialInstance::setFloat(std::string_view inName, float inValue)
//{
//	BufferHandle parameterHandle = getParameterBufferHandle(proxyHandle, materialHandle, inName);
//	float* parameterMem = (float*)render::getRenderBackend()->getDevice().getMaterialInstanceBuffer(parameterHandle);
//	*parameterMem = inValue;
//}
//
//void MaterialInstance::setVec3(std::string_view inName, const glm::vec3& inValue)
//{
//	BufferHandle parameterHandle = getParameterBufferHandle(proxyHandle, materialHandle, inName);
//	glm::vec3* parameterMem = (glm::vec3*)render::getRenderBackend()->getDevice().getMaterialInstanceBuffer(parameterHandle);
//	*parameterMem = inValue;
//}
//
//void MaterialInstance::setVec4(std::string_view inName, const glm::vec4& inValue)
//{
//	BufferHandle parameterHandle = getParameterBufferHandle(proxyHandle, materialHandle, inName);
//	glm::vec4* parameterMem = (glm::vec4*)render::getRenderBackend()->getDevice().getMaterialInstanceBuffer(parameterHandle);
//	*parameterMem = inValue;
//}
//
//void MaterialInstance::setMat4(std::string_view inName, const glm::mat4& inValue)
//{
//	BufferHandle parameterHandle = getParameterBufferHandle(proxyHandle, materialHandle, inName);
//	glm::mat4* parameterMem = (glm::mat4*)render::getRenderBackend()->getDevice().getMaterialInstanceBuffer(parameterHandle);
//	*parameterMem = inValue;
//}
//
//void MaterialInstance::setTexture(std::string_view inName, ResourceHandle inValue)
//{
//	BufferHandle parameterHandle = getParameterBufferHandle(proxyHandle, materialHandle, inName);
//	uint32_t* parameterMem = (uint32_t*)render::getRenderBackend()->getDevice().getMaterialInstanceBuffer(parameterHandle);
//	uint32_t textureIndex = render::getRenderBackend()->getDevice().addTexture(inValue);
//	*parameterMem = textureIndex;
//}