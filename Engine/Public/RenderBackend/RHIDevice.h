#pragma once

#include <string_view>

#include "Render/MaterialConfig.h"

class RHIDevice
{
public:
	RHIDevice() = default;
	virtual ~RHIDevice() = default;

	RHIDevice(const RHIDevice& inOther) = delete;
	RHIDevice& operator=(const RHIDevice& inOther) = delete;

	RHIDevice(RHIDevice&& inOther) = delete;
	RHIDevice& operator=(RHIDevice&& inOther) = delete;

public:
	virtual GPUAllocHandle createImage(const uint8_t* inData, size_t inWidth, size_t inHeight, size_t inNrChannels) = 0;
	virtual void destroyImage(GPUAllocHandle inHandle) = 0;

	virtual GPUAllocHandle createAndFillBuffer(size_t inSize, void* inData, EBufferType inType) = 0;
	virtual void destroyBuffer(GPUAllocHandle inHandle) = 0;

	virtual uint32_t compileShaderProgram(const std::vector<std::string_view>& inShaderPaths) = 0;
	virtual void getShaderProgramParameters(uint32_t inShaderProgram, std::vector<ShaderParameter>& outParameters, uint32_t& outParametersSize) const = 0;
	virtual void setupMaterial(uint32_t inShaderProgram
		, std::array<uint32_t, FRAME_COUNT>& outFrameDescriptorSets
		, uint32_t& outTextureDescriptorSet
		, uint32_t& outMaterialDescriptorSet) = 0;
	virtual BufferHandle pushMaterialData(void* inData, uint32_t inSize) = 0;
};