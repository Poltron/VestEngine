#include "Core/Resources/Material.h"

#include <glm/glm.hpp>
#include <vector>

#include "Core/Ensure.h"

Material::Material(const MaterialDesc& inDesc, ResourceHandle inDefaultInstance, uint32_t inShaderProgram, std::vector<ShaderParameter>&& inParameters, uint32_t inParametersSize)
	: defaultInstance(inDefaultInstance), shaderProgram(inShaderProgram), parameters(std::move(inParameters))
{
	path = inDesc.path;
	name = inDesc.name;
	type = inDesc.type;
	blendMode = inDesc.blendMode;
	topology = inDesc.topology;
	polygonMode = inDesc.polygonMode;
	cullingMode = inDesc.cullingMode;
	frontFace = inDesc.frontFace;
	
	parametersBuffer.reserve(inParametersSize);
	updateParametersBuffer(inDesc.defaultValues);
}

const ShaderParameter& Material::getParameter(std::string_view inName) const
{
	for (uint32_t i = 0; i < parameters.size(); ++i)
	{
		if (parameters[i].name == inName)
		{
			return parameters[i];
		}
	}

	ensure(false);
	return parameters[0];
}

void Material::updateParametersBuffer(const std::unordered_map<std::string, MaterialDesc::ShaderParameterValue>& inDefaultValues)
{
	for (const ShaderParameter& parameter : parameters)
	{
		auto value = inDefaultValues.find(parameter.name);
		if (value == inDefaultValues.end())
		{
			std::cerr << "Error: Parameter " << parameter.name << " has no default value." << std::endl;
			continue;
		}

		switch (parameter.parameterType)
		{
		case EMaterialParameterType::UINT:
		{
			uint32_t idx = 0;
			if (std::holds_alternative<std::string>(value->second))
			{
				std::string texturePath = std::get<std::string>(value->second);
				// do something...
				idx = 0;
			}
			else
			{
				idx = std::get<uint32_t>(value->second);
			}

			uint32_t defaultValue = 0;
			parametersBuffer.place(parameter.offset, &defaultValue, parameter.size);
			break;
		}
		case EMaterialParameterType::INT:
		{
			int32_t defaultValue = std::get<int32_t>(value->second);
			parametersBuffer.place(parameter.offset, &defaultValue, parameter.size);
			break;
		}
		case EMaterialParameterType::FLOAT:
		{
			float defaultValue = std::get<float>(value->second);
			parametersBuffer.place(parameter.offset, &defaultValue, parameter.size);
			break;
		}
		case EMaterialParameterType::VEC2:
		{
			glm::vec2 defaultValue = std::get<glm::vec2>(value->second);
			parametersBuffer.place(parameter.offset, &defaultValue, parameter.size);
			break;
		}
		case EMaterialParameterType::VEC3:
		{
			glm::vec3 defaultValue = std::get<glm::vec3>(value->second);
			parametersBuffer.place(parameter.offset, &defaultValue, parameter.size);
			break;
		}
		case EMaterialParameterType::VEC4:
		{
			glm::vec4 defaultValue = std::get<glm::vec4>(value->second);
			parametersBuffer.place(parameter.offset, &defaultValue, parameter.size);
			break;
		}
		}
	}
}