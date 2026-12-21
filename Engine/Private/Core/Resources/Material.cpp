#include "Core/Resources/Material.h"

#include <simdjson.h>
#include <vector>

#include "Core/Engine.h"
#include "Core/Ensure.h"
#include "Core/FileSystem.h"
#include "Core/ResourcesManager.h"
#include "Render/Renderer.h"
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

bool Material::loadFromPath(std::string_view inPath)
{
	using namespace simdjson;
	
	padded_string json = padded_string::load(inPath);
	ondemand::parser parser; 
	ondemand::document data = parser.iterate(json);
	std::cout << data.count_fields().value() << " fields." << std::endl;

	name = data["name"].get_string();
	type = getTypeFromStr(data["type"].get_string());
	blendMode = getBlendModeFromStr(data["blendMode"].get_string());
	polygonMode = getPolygonModeFromStr(data["polygonMode"].get_string());
	topology = getTopologyFromStr(data["topology"].get_string());
	cullingMode = getCullingModeFromStr(data["cullingMode"].get_string());
	frontFace = getFrontFaceFromStr(data["frontFace"].get_string());
	vertex = data["vertex"].get_string();
	fragment = data["fragment"].get_string();

	ondemand::object parameters = data["parameters"].get_object();
	for (ondemand::field field : parameters)
	{
		std::string key = std::string(field.unescaped_key());
		std::cout << "field: " << key << std::endl;
		
		ondemand::value value = field.value();
		switch (value.type())
		{
		case ondemand::json_type::string:
		{
			// note: strings can only be textures
			std::string valueString = std::string(value.get_string());
			defaultValues.insert({ key, valueString });
			break;
		}
		case ondemand::json_type::number:
		{
			ondemand::number num = value.get_number();
			switch (num.get_number_type())
			{
			case ondemand::number_type::floating_point_number:
				defaultValues.insert({ key, value.get_float() });
				break;
			case ondemand::number_type::signed_integer:
				defaultValues.insert({ key, value.get_int32() });
				break;
			case ondemand::number_type::unsigned_integer:
				defaultValues.insert({ key, value.get_uint32() });
				break;
			}
			break;
		}
		case ondemand::json_type::array:
		{
			ondemand::array array = value.get_array();
			switch (array.count_elements())
			{
			case 2:
				defaultValues.insert({ key, glm::vec2(array.at(0).get_int32(), array.at(1).get_int32()) });
				break;
			case 3:
				defaultValues.insert({ key, glm::vec3(array.at(0).get_int32(), array.at(1).get_int32(), array.at(2).get_int32()) });
				break;
			case 4:
				int i = 0;
				std::array<int32_t, 4> values;
				for (auto elem : array)
				{ 
					values[i] = elem.get_int32();
					++i;
				}
				defaultValues.insert({ key, glm::vec4(values[0], values[1], values[2], values[3])});
				break;
			}
			break;
		}
		}
	}

	return true;
}