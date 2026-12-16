#pragma once
#include "Core/Allocators/LinearAllocator.h"
#include "Render/GPUHandle.h"
#include "Render/PipelineDesc.h"

enum class ECommandType : uint32_t
{
	StartRenderpass,
	EndRenderpass,
	BindMaterial,
	DrawIndexed
};

struct CommandHeader
{
	uint32_t size;
	ECommandType type;
};

struct StartRenderpassCommand
{
	ERenderPass pass = ERenderPass::MAX;
};

struct EndRenderpassCommand
{
	ERenderPass pass = ERenderPass::MAX;
};

struct BindMaterialCommand
{
	GPUProxyHandle material = GPUProxyHandle::invalid;;
};

struct DrawIndexCommand
{
	GPUProxyHandle mesh = GPUProxyHandle::invalid;
	glm::mat4 model;
};

class RHICommandRecorder final
{
	LinearAllocator commands;

public:
	const LinearAllocator& getCommands() const { return commands; }

	RHICommandRecorder();
	~RHICommandRecorder() = default;

	RHICommandRecorder(const RHICommandRecorder& inOther) = delete;
	RHICommandRecorder& operator=(const RHICommandRecorder& inOther) = delete;

	RHICommandRecorder(RHICommandRecorder&& inOther) = delete;
	RHICommandRecorder& operator=(RHICommandRecorder&& inOther) = delete;

	void add(const CommandHeader* inHeaderData, const void* inCommandData);
	void reset();
};