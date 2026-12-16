#pragma once

#include <array>
#include <functional>

#include "Core/Ensure.h"
#include "Render/GPUHandle.h"
#include "Render/ShaderStructs.h"
#include "Render/Vertex.h"
#include "Render/Resources/TextureProxy.h"

#define MAXSHADERSCOUNT 2

enum class ERenderPass : uint8_t
{
	GEOMETRY = 0,
	DEBUG,
	MAX
};

enum class EPrimitiveTopology : uint8_t
{
	POINT_LIST = 0,
	LINE_LIST,
	TRIANGLE_LIST
};

enum class EPolygonMode : uint8_t
{
	FILL = 0,
	LINE,
	POINT,
};

enum class ECullingMode : uint8_t
{
	FRONT = 0,
	BACK,
};

enum class EFrontFace : uint8_t
{
	COUNTER_CLOCKWISE = 0,
	CLOCKWISE,
};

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
	uint32_t width;
	uint32_t height;

	std::array<uint32_t, MAXSHADERSCOUNT> shaders;

	std::vector<VertexInputAttribute> vertexInputs;
	std::vector<ShaderParameter> parameters;

};

template<>
struct std::hash<PipelineDesc>
{
	size_t operator()(const PipelineDesc& inPipelineState) const
	{
		return std::hash<uint32_t>{}((uint32_t)inPipelineState.topology
			^ (uint32_t)inPipelineState.rasterizationState.cullingMode << 1
			^ (uint32_t)inPipelineState.rasterizationState.frontFace << 2
			^ (uint32_t)inPipelineState.rasterizationState.polygonMode << 3
			^ (uint32_t)inPipelineState.renderPass << 4
			^ (uint32_t)inPipelineState.shaders[0] << 5
			^ (uint32_t)inPipelineState.shaders[1] << 6);

		// add vertexInputAttributes
		// add parameters
	}
};