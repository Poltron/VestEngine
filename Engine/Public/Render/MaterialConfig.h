#pragma once

#include "Core/Allocators/BlockAllocator.h"

#include <string>

enum class EMaterialBlendMode : uint8_t
{
	OPAQUE
};

enum class EMaterialType : uint8_t
{
	LIT,
	UNLIT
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
	FRONT_AND_BACK
};

enum class EFrontFace : uint8_t
{
	COUNTER_CLOCKWISE = 0,
	CLOCKWISE,
};

enum class EMaterialParameterType : uint8_t
{
	UINT,
	INT,
	FLOAT,
	VEC2,
	VEC3,
	VEC4,
	MAT4
};

struct ShaderParameter
{
	//todo: replace by inplace_string
	std::string name;
	EMaterialParameterType parameterType;
	uint32_t binding;
	uint32_t size;
	uint32_t offset;
};

namespace material
{
	inline EMaterialType getTypeFromStr(std::string_view inString)
	{
		if (inString == "lit")
		{
			return EMaterialType::LIT;
		}
		else if (inString == "unlit")
		{
			return EMaterialType::UNLIT;
		}

		assert(false);
		return EMaterialType::UNLIT;
	}

	inline EMaterialBlendMode getBlendModeFromStr(std::string_view inString)
	{
		if (inString == "opaque")
		{
			return EMaterialBlendMode::OPAQUE;
		}

		assert(false);
		return EMaterialBlendMode::OPAQUE;
	}

	inline EPolygonMode getPolygonModeFromStr(std::string_view inString)
	{
		if (inString == "point")
		{
			return EPolygonMode::POINT;
		}
		if (inString == "line")
		{
			return EPolygonMode::LINE;
		}
		if (inString == "fill")
		{
			return EPolygonMode::FILL;
		}

		assert(false);
		return EPolygonMode::FILL;
	}

	inline EPrimitiveTopology getTopologyFromStr(std::string_view inString)
	{
		if (inString == "pointList")
		{
			return EPrimitiveTopology::POINT_LIST;
		}
		if (inString == "lineList")
		{
			return EPrimitiveTopology::LINE_LIST;
		}
		if (inString == "triangleList")
		{
			return EPrimitiveTopology::TRIANGLE_LIST;
		}

		assert(false);
		return EPrimitiveTopology::TRIANGLE_LIST;
	}

	inline ECullingMode getCullingModeFromStr(std::string_view inString)
	{
		if (inString == "front")
		{
			return ECullingMode::FRONT;
		}
		if (inString == "back")
		{
			return ECullingMode::BACK;
		}

		assert(false);
		return ECullingMode::FRONT;
	}

	inline EFrontFace getFrontFaceFromStr(std::string_view inString)
	{
		if (inString == "clockwise")
		{
			return EFrontFace::CLOCKWISE;
		}
		if (inString == "counterClockwise")
		{
			return EFrontFace::COUNTER_CLOCKWISE;
		}

		assert(false);
		return EFrontFace::COUNTER_CLOCKWISE;
	}
}