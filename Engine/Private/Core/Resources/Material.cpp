#include "Core/Resources/Material.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <vector>

#include "Core/Engine.h"
#include "Core/Ensure.h"
#include "Core/FileSystem.h"
#include "Core/ResourcesManager.h"
#include "Render/Renderer.h"
#include "Render/ShaderStructs.h"
#include "RenderBackend/RenderBackend.h"

namespace
{
	EMaterialType getTypeFromStr(std::string_view inString)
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

	EMaterialBlendMode getBlendModeFromStr(std::string_view inString)
	{
		if (inString == "opaque")
		{
			return EMaterialBlendMode::OPAQUE;
		}

		assert(false);
		return EMaterialBlendMode::OPAQUE;
	}

	EPolygonMode getPolygonModeFromStr(std::string_view inString)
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

	EPrimitiveTopology getTopologyFromStr(std::string_view inString)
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

	ECullingMode getCullingModeFromStr(std::string_view inString)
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

	EFrontFace getFrontFaceFromStr(std::string_view inString)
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

Material::Material(const std::string&& inPath, ResourceHandle inDefaultInstance)
	: path(inPath), defaultInstance(inDefaultInstance)
{
	loadFromPath(File::getResourcesDir() + path);
}

bool Material::loadFromPath(std::string_view inPath)
{
	using nlohmann::json;

	std::vector<char> content;
	if (!File::readFile(inPath.data(), content))
	{
		return false;
	}

	if (!json::accept(content))
	{
		std::cerr << "error: Material contains invalid json " << inPath << std::endl;
		return false;
	}

	json data = json::parse(content);
	name = data["name"].get<std::string>();
	type = getTypeFromStr(data["type"].get<std::string>());
	blendMode = getBlendModeFromStr(data["blendMode"].get<std::string>());
	polygonMode = getPolygonModeFromStr(data["polygonMode"].get<std::string>());
	topology = getTopologyFromStr(data["topology"].get<std::string>());
	cullingMode = getCullingModeFromStr(data["cullingMode"].get<std::string>());
	frontFace = getFrontFaceFromStr(data["frontFace"].get<std::string>());
	vertex = data["vertex"].get<std::string>();
	fragment = data["fragment"].get<std::string>();

	json parametersJson = data["parameters"];
	if (!parametersJson.is_array())
	{
		return false;
	}
	// todo: check if parameters work
	for (uint8_t i = 0; i < parametersJson.size(); ++i)
	{
		std::string key = parametersJson[i][0].get<std::string>();
		json value = parametersJson[i][1];
		if (value.is_array())
		{
			switch (value.size())
			{
			case 2:
				parameters.insert({ key, glm::vec2() });
				break;
			case 3:
				parameters.insert({ key, glm::vec3() });
				break;
			case 4:
				parameters.insert({ key, glm::vec4() });
				break;
			}
		}
		else if (float f = value.get<float>())
		{
			parameters.insert({ key, f });
		}
		else if (int32_t i = value.get<int32_t>())
		{
			parameters.insert({ key, i });
		}
		else if (uint32_t u = value.get<uint32_t>())
		{
			parameters.insert({ key, u });
		}
	}

	return true;
}