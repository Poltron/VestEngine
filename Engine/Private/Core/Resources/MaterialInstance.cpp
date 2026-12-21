#include "Core/Resources/MaterialInstance.h"

#include "Core/Engine.h"
#include "Core/ResourcesManager.h"
#include "Core/Resources/Material.h"
#include "Render/Renderer.h"
#include "Render/Resources/MaterialProxy.h"

MaterialInstance::MaterialInstance(const Material* inParent, ResourceHandle inParentHandle)
	: parentHandle(inParentHandle)
{
	// todo: need to do the actual layout of parameters in memory
	// add this buffer into the material, and the matinstance at start just memcpies it
	// just like the materilaproxy will only have to memcpy the matisntance buffer
	// bindings = inParent->getParameters();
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

void MaterialInstance::getData(void*& outData, uint32_t& outSize) const
{
	outData = (void*)bindings.get(0);
	outSize = (uint32_t)bindings.size(); 
}

void MaterialInstance::setUint(std::string_view inName, uint32_t inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	uint32_t* parameterMem = (uint32_t*)bindings.get(parameter.offset);
	*parameterMem = inValue;
}

void MaterialInstance::setInt(std::string_view inName, int32_t inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	int32_t* parameterMem = (int32_t*)bindings.get(parameter.offset);
	*parameterMem = inValue;
}

void MaterialInstance::setFloat(std::string_view inName, float inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	float* parameterMem = (float*)bindings.get(parameter.offset);
	*parameterMem = inValue;
}

void MaterialInstance::setVec3(std::string_view inName, const glm::vec3& inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	glm::vec3* parameterMem = (glm::vec3*)bindings.get(parameter.offset);
	*parameterMem = inValue;
}

void MaterialInstance::setVec4(std::string_view inName, const glm::vec4& inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	glm::vec4* parameterMem = (glm::vec4*)bindings.get(parameter.offset);
	*parameterMem = inValue;
}

void MaterialInstance::setTexture(std::string_view inName, ResourceHandle inValue)
{
	const Material* material = engine::getResources()->getMaterial(parentHandle);
	const ShaderParameter& parameter = material->getParameter(inName);
	uint32_t* parameterMem = (uint32_t*)bindings.get(parameter.offset);
	
	// todo
	uint32_t textureIndex = 0; // render::getRenderer()->addTexture(inValue);
	*parameterMem = textureIndex;
}