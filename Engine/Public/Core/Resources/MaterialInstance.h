#pragma once

#include "glm/vec3.hpp"
#include <string>
#include <vector>

#include "Core/ResourceHandle.h"
#include "Core/Resources/Material.h"
#include "Render/GPUHandle.h"
#include "RenderBackend_Vulkan/VulkanShaderHelper.h"

class MaterialInstance
{
	GPUProxyHandle proxyHandle;
	ResourceHandle parentHandle;
	MaterialParameters parameters;

public:
	ResourceHandle getParent() const { return parentHandle; }
	GPUProxyHandle getProxyHandle() const { return proxyHandle; }
	const MaterialParameters& getParameters() { return parameters; }

	MaterialInstance() = delete;
	MaterialInstance(const Material* inParent, ResourceHandle inParentHandle);
	~MaterialInstance();

	MaterialInstance(const MaterialInstance& inOther) = delete;
	MaterialInstance& operator=(const MaterialInstance& inOther) = delete;

	MaterialInstance(MaterialInstance&& inOther) noexcept;
	MaterialInstance& operator=(MaterialInstance&& inOther) noexcept;

	void set(std::string_view inName, const MaterialParameter& inValue);

	//uint32_t getUint(std::string_view inName) const;
	//glm::vec4 getVec4(std::string_view inName) const;

	//void setFloat(std::string_view inName, float inValue);
	//void setVec3(std::string_view inName, const glm::vec3& inValue);
	//void setVec4(std::string_view inName, const glm::vec4& inValue);
	//void setMat4(std::string_view inName, const glm::mat4& inValue);
	//void setTexture(std::string_view inName, ResourceHandle inValue);
};