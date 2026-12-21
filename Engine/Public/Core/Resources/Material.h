#pragma once

#include <glm/fwd.hpp>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "Core/ResourceHandle.h"
#include "Render/MaterialConfig.h"

enum class EMaterialBlendMode : uint8_t
{
	OPAQUE
};

enum class EMaterialType : uint8_t
{
	LIT,
	UNLIT
};

class Material
{
	std::string path;

	std::string name;
	EMaterialType type;
	EMaterialBlendMode blendMode;

	EPrimitiveTopology topology;
	EPolygonMode polygonMode;
	ECullingMode cullingMode;
	EFrontFace frontFace;

	std::string vertex;
	std::string fragment;

	ResourceHandle defaultInstance;
	std::vector<ShaderParameter> parameters;

	using ShaderParameterValue = std::variant<uint32_t, int32_t, float, glm::vec2, glm::vec3, glm::vec4, std::string>;
	std::unordered_map<std::string, ShaderParameterValue> defaultValues;

public:
	std::string_view getName() const { return name; }
	EMaterialType getType() const { return type; }
	EMaterialBlendMode getBlendMode() const { return blendMode; }
	EPolygonMode getPolygonMode() const { return polygonMode; }
	EPrimitiveTopology getTopology() const { return topology; };
	ECullingMode getCullingMode() const { return cullingMode; }
	EFrontFace getFrontFace() const { return frontFace; }

	std::string_view getVertex() const { return vertex; }
	std::string_view getFragment() const { return fragment; }
	ResourceHandle getDefaultInstance() const { return defaultInstance; }

	const std::vector<ShaderParameter>& getParameters() const { return parameters; }

	Material() = delete;
	Material(const std::string&& inPath, ResourceHandle inDefaultInstance);

	const ShaderParameter& getParameter(std::string_view inName) const;

private:
	bool loadFromPath(std::string_view inPath);
};