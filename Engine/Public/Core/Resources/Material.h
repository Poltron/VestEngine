#pragma once

#include <string>
#include <variant>

#include "Core/ResourceHandle.h"
#include "Render/PipelineDesc.h"
#include "Render/ShaderStructs.h"

enum class EMaterialBlendMode : uint8_t
{
	OPAQUE
};

enum class EMaterialType : uint8_t
{
	LIT,
	UNLIT
};

using MaterialParameter = std::variant<float, int32_t, uint32_t, glm::vec2, glm::vec3, glm::vec4>;
using MaterialParameters = std::unordered_map<std::string, MaterialParameter>;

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

	MaterialParameters parameters;
	ResourceHandle defaultInstance;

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

	const MaterialParameters& getParameters() const { return parameters; }
	ResourceHandle getDefaultInstance() const { return defaultInstance; }

	Material() = delete;
	Material(const std::string&& inPath, ResourceHandle inDefaultInstance);

private:
	bool loadFromPath(std::string_view inPath);
};