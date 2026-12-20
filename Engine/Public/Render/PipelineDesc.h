#pragma once

#include <array>
#include <functional>
#include <xxhash.h>

#include "Core/Ensure.h"
#include "Render/GPUHandle.h"
#include "Render/ShaderStructs.h"
#include "Render/RenderPass.h"
#include "Render/Vertex.h"
#include "Render/Resources/TextureProxy.h"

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
	FRONT_AND_BACK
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