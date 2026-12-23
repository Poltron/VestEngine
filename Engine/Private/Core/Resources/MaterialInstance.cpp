#include "Core/Resources/MaterialInstance.h"

#include "Core/Engine.h"
#include "Core/ResourcesManager.h"
#include "Core/Resources/Material.h"
#include "Render/Renderer.h"
#include "Render/Resources/MaterialProxy.h"

MaterialInstance::MaterialInstance(ResourceHandle inParentHandle, GPUProxyHandle inProxyHandle, const BlockAllocator& inDefaultParametersBuffer)
	: parentHandle(inParentHandle), proxyHandle(inProxyHandle), parametersBuffer(inDefaultParametersBuffer)
{}

MaterialInstance::MaterialInstance(MaterialInstance&& inOther) noexcept
	: parentHandle(inOther.parentHandle), proxyHandle(inOther.proxyHandle), parametersBuffer(std::move(inOther.parametersBuffer))
{
	inOther.parentHandle = ResourceHandle::invalid;
	inOther.proxyHandle = GPUProxyHandle::invalid;
	inOther.parametersBuffer.reset();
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

void MaterialInstance::getData(void*& outData, uint32_t& outSize) const
{
	outData = (void*)parametersBuffer.get(0);
	outSize = (uint32_t)parametersBuffer.size(); 
}

void MaterialInstance::setUint(std::string_view inName, uint32_t inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	parametersBuffer.place(parameter.offset, &inValue, parameter.size);
}

void MaterialInstance::setInt(std::string_view inName, int32_t inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	parametersBuffer.place(parameter.offset, &inValue, parameter.size);
}

void MaterialInstance::setFloat(std::string_view inName, float inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	parametersBuffer.place(parameter.offset, &inValue, parameter.size);
}

void MaterialInstance::setVec3(std::string_view inName, const glm::vec3& inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	parametersBuffer.place(parameter.offset, &inValue, parameter.size);
}

void MaterialInstance::setVec4(std::string_view inName, const glm::vec4& inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	parametersBuffer.place(parameter.offset, &inValue, parameter.size);
}

void MaterialInstance::setTexture(std::string_view inName, ResourceHandle inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	uint32_t* parameterMem = (uint32_t*)parametersBuffer.get(parameter.offset);
	
	const Texture* texture = engine::getResources()->getTexture(inValue);
	const TextureProxy& proxy = render::getRenderer()->getTextureProxy(texture->getProxyHandle());

	// todo: a texture proxy should hold the index a texture has and the descriptorset it is a part of
	// render::getRenderer()->addTexture(inValue);

	uint32_t textureIndex = 0; 
	*parameterMem = textureIndex;
}