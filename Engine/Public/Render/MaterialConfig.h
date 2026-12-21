#pragma once

#include <string>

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