#pragma once

#include "glm/vec3.hpp"
#include <string>
#include <vector>

#include "Core/Allocators/LinearAllocator.h"
#include "Core/ResourceHandle.h"
#include "Core/Resources/Material.h"
#include "Render/GPUHandle.h"
#include "RenderBackend_Vulkan/VulkanShaderHelper.h"

class MaterialInstance
{
	GPUProxyHandle proxyHandle;
	ResourceHandle parentHandle;
	BlockAllocator parametersBuffer;

public:
	ResourceHandle getParent() const { return parentHandle; }
	GPUProxyHandle getProxyHandle() const { return proxyHandle; }
	const BlockAllocator& getParametersBuffer() const { return parametersBuffer; }

	MaterialInstance() = delete;
	MaterialInstance(ResourceHandle inParentHandle, GPUProxyHandle inProxyHandle, const BlockAllocator& inDefaultParametersBuffer);
	~MaterialInstance() = default;

	MaterialInstance(const MaterialInstance& inOther) = delete;
	MaterialInstance& operator=(const MaterialInstance& inOther) = delete;

	MaterialInstance(MaterialInstance&& inOther) noexcept;
	MaterialInstance& operator=(MaterialInstance&& inOther) noexcept;

	void getData(void*& outData, uint32_t& outSize) const;

	void setInt(std::string_view inName, int32_t inValue);
	void setUint(std::string_view inName, uint32_t inValue);
	void setFloat(std::string_view inName, float inValue);
	void setVec3(std::string_view inName, const glm::vec3& inValue);
	void setVec4(std::string_view inName, const glm::vec4& inValue);
	void setTexture(std::string_view inName, ResourceHandle inValue);
};