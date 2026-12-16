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

	virtual uint32_t getShader(std::string_view inPath) = 0;
	virtual uint32_t compileShader(std::string_view inPath, EShaderStageFlagBits inShaderStage) = 0;
	virtual uint32_t findPipeline(size_t inHash) = 0;
	virtual uint32_t createPipeline(const PipelineDesc& inDesc) = 0;

	virtual BufferHandle reserveMaterialBuffer(void* inData, uint32_t inSize) = 0;
};