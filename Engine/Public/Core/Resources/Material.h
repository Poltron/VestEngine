#pragma once

#include <glm/fwd.hpp>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "Core/ResourceHandle.h"
#include "Core/Allocators/LinearAllocator.h"
#include "Render/MaterialConfig.h"

struct MaterialDesc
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

	using ShaderParameterValue = std::variant<uint32_t, int32_t, float, glm::vec2, glm::vec3, glm::vec4, std::string>;
	std::unordered_map<std::string, ShaderParameterValue> defaultValues;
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

	std::vector<ShaderParameter> parameters;
	BlockAllocator parametersBuffer;

	// todo: no londer needed when a MaterialSystem is in place ?
	ResourceHandle defaultInstance;
	uint32_t shaderProgram;

public:
	Material() = delete;
	Material(const MaterialDesc& inDesc, ResourceHandle inDefaultInstance, uint32_t inShaderProgram, std::vector<ShaderParameter>&& inParameters, uint32_t inParametersSize);

	std::string_view getName() const { return name; }
	EMaterialType getType() const { return type; }
	EMaterialBlendMode getBlendMode() const { return blendMode; }
	EPolygonMode getPolygonMode() const { return polygonMode; }
	EPrimitiveTopology getTopology() const { return topology; };
	ECullingMode getCullingMode() const { return cullingMode; }
	EFrontFace getFrontFace() const { return frontFace; }
	const std::vector<ShaderParameter>& getParameters() const { return parameters; }
	const BlockAllocator& getParametersBuffer() const { return parametersBuffer; };

	ResourceHandle getDefaultInstance() const { return defaultInstance; }
	uint32_t getShaderProgram() const { return shaderProgram; }

	const ShaderParameter& getParameter(std::string_view inName) const;
	void updateParametersBuffer(const std::unordered_map<std::string, MaterialDesc::ShaderParameterValue>& inValues);
};