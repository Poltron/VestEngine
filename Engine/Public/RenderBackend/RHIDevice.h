#pragma once

#include <string_view>

#include "Render/ShaderStructs.h"

struct PipelineDesc;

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

	virtual uint32_t compileShaderProgram(const std::array<std::string_view, MAX_SHADER_COUNT>& inShaders) = 0;
	virtual void createMaterialData(const MaterialParameters& inParameters
		, uint32_t inShaderProgram
		, std::array<uint32_t, FRAME_COUNT>& outFrameDescriptorSets
		, uint32_t& outTextureDescriptorSet
		, uint32_t& outMaterialDescriptorSet
		, BufferHandle& outMaterialBufferHandle) = 0;
	virtual void pushMaterialData(const MaterialParameters& inParameters, uint32_t inShaderProgram) = 0;
};