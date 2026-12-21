#pragma once

#include <array>
#include <functional>
#include <xxhash.h>

#include "Render/MaterialConfig.h"
#include "Render/RenderPass.h"
#include "Render/Vertex.h"

struct RasterizationState
{
	EPolygonMode polygonMode;
	ECullingMode cullingMode;
	EFrontFace frontFace;
};

struct PipelineDesc
{
	EPrimitiveTopology topology;
	RasterizationState rasterizationState;

	ERenderPass renderPass;
	uint32_t shaderProgram;
};

template<>
struct std::hash<PipelineDesc>
{
	size_t operator()(const PipelineDesc& inPipelineState) const
	{
		return XXH3_64bits(&inPipelineState, sizeof(PipelineDesc));
	}
};