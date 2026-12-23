#include "Core/ResourcesManager.h"

#include <simdjson.h>

#include "Core/FileSystem.h"
#include "Render/Renderer.h"
#include "RenderBackend/RenderBackend.h"
#include "RenderBackend/RHIDevice.h"

namespace
{
	bool loadMaterialJson(std::string_view inPath, MaterialDesc& outDesc)
	{
		using namespace simdjson;

		padded_string json = padded_string::load(inPath);
		ondemand::parser parser;
		ondemand::document data = parser.iterate(json);
		std::cout << data.count_fields().value() << " fields." << std::endl;

		outDesc.name = data["name"].get_string();
		outDesc.type = material::getTypeFromStr(data["type"].get_string());
		outDesc.blendMode = material::getBlendModeFromStr(data["blendMode"].get_string());
		outDesc.polygonMode = material::getPolygonModeFromStr(data["polygonMode"].get_string());
		outDesc.topology = material::getTopologyFromStr(data["topology"].get_string());
		outDesc.cullingMode = material::getCullingModeFromStr(data["cullingMode"].get_string());
		outDesc.frontFace = material::getFrontFaceFromStr(data["frontFace"].get_string());
		outDesc.vertex = data["vertex"].get_string();
		outDesc.fragment = data["fragment"].get_string();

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
				outDesc.defaultValues.insert({ key, valueString });
				break;
			}
			case ondemand::json_type::number:
			{
				ondemand::number num = value.get_number();
				switch (num.get_number_type())
				{
				case ondemand::number_type::floating_point_number:
					outDesc.defaultValues.insert({ key, value.get_float() });
					break;
				case ondemand::number_type::signed_integer:
					outDesc.defaultValues.insert({ key, value.get_int32() });
					break;
				case ondemand::number_type::unsigned_integer:
					outDesc.defaultValues.insert({ key, value.get_uint32() });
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
					outDesc.defaultValues.insert({ key, glm::vec2(array.at(0).get_int32(), array.at(1).get_int32()) });
					break;
				case 3:
					outDesc.defaultValues.insert({ key, glm::vec3(array.at(0).get_int32(), array.at(1).get_int32(), array.at(2).get_int32()) });
					break;
				case 4:
					int i = 0;
					std::array<int32_t, 4> values;
					for (auto elem : array)
					{
						values[i] = elem.get_int32();
						++i;
					}
					outDesc.defaultValues.insert({ key, glm::vec4(values[0], values[1], values[2], values[3]) });
					break;
				}
				break;
			}
			}
		}

		return true;
	}
}

ResourcesManager::ResourcesManager()
{
	models.reserve(MAX_RESOURCES);
	materials.reserve(MAX_RESOURCES);
	materialInstances.reserve(MAX_MATINSTANCES);
	textures.reserve(MAX_RESOURCES);
}

ResourcesManager::~ResourcesManager()
{
	textures.clear();
	materials.clear();
	materialInstances.clear();
	models.clear();
}

ResourceHandle ResourcesManager::loadModel(std::string inPath)
{
	// note: what's the o() of iterating through an unordered_map ?
	for (const auto& loadedModel : modelsLookup)
	{
		if (loadedModel.second->getPath() == inPath)
		{
			//std::cout << "INFO : Found existing model for " << inPath << std::endl;
			return loadedModel.first;
		}
	}

	if (modelHandleCounter > MAX_RESOURCES)
	{
		std::cout << "ERROR : Max model resources reached" << std::endl;
		return ResourceHandle::invalid;
	}

	Model& model = models.emplace_back(std::move(inPath));

	ResourceHandle handle(modelHandleCounter);
	modelsLookup.insert({ handle, &model });
	modelHandleCounter++;

	std::cout << "INFO : Loaded model " << handle.handle << " ( " << model.getPath() << " )" << std::endl;

	return handle;
}

ResourceHandle ResourcesManager::createModel(std::vector<Mesh>&& inMeshes, std::string inName)
{
	// note: what's the o() of iterating through an unordered_map ?
	for (const auto& loadedModel : modelsLookup)
	{
		if (loadedModel.second->getPath() == inName)
		{
			//std::cout << "INFO : Found existing model for " << inName << std::endl;
			return loadedModel.first;
		}
	}

	if (modelHandleCounter > MAX_RESOURCES)
	{
		std::cout << "ERROR : Max model resources reached" << std::endl;
		return ResourceHandle::invalid;
	}

	Model& model = models.emplace_back(std::move(inMeshes), std::move(inName));

	ResourceHandle handle(modelHandleCounter);
	modelsLookup.insert({ handle, &model });
	modelHandleCounter++;

	std::cout << "INFO : Created model " << handle.handle << " ( " << model.getPath() << " )" << std::endl;

	return handle;
}

ResourceHandle ResourcesManager::loadTexture(std::string inPath, std::string inType)
{
	// note: what's the o() of iterating through an unordered_map ?
	for (const auto& loadedTexture : texturesLookup)
	{
		if (loadedTexture.second->getPath() == inPath)
		{
			//std::cout << "INFO : Found existing texture for " << inPath << std::endl;
			return loadedTexture.first;
		}
	}

	if (textureHandleCounter > MAX_RESOURCES)
	{
		std::cout << "ERROR : Max texture resources reached" << std::endl;
		return ResourceHandle::invalid;
	}
	
	Texture& texture = textures.emplace_back(std::move(inPath), std::move(inType));

	ResourceHandle handle(textureHandleCounter);
	texturesLookup.insert({ handle, &texture });
	textureHandleCounter++;

	std::cout << "INFO : Loaded texture " << handle.handle << " ( " << texture.getPath() << " )" << std::endl;

	return handle;
}

ResourceHandle ResourcesManager::loadMaterial(std::string inPath)
{
	MaterialDesc materialDesc;
	loadMaterialJson(File::getResourcesDir() + inPath, materialDesc);
	
	uint32_t shaderProgram = render::getDevice()->compileShaderProgram({ materialDesc.vertex, materialDesc.fragment });

	std::vector<ShaderParameter> materialParameters;
	uint32_t materialParametersSize;
	render::getDevice()->getShaderProgramParameters(shaderProgram, materialParameters, materialParametersSize);

	ResourceHandle matHandle = reserveMaterial();
	if (!matHandle.isValid())
	{
		return ResourceHandle::invalid;
	}

	ResourceHandle matInstHandle = reserveMaterialInstance();
	if (!matInstHandle.isValid())
	{
		return ResourceHandle::invalid;
	}

	Material& material = materials.emplace_back(materialDesc, matInstHandle, shaderProgram, std::move(materialParameters), materialParametersSize);
	materialsLookup.insert({ matHandle, &material });
	std::cout << "INFO : Loaded material " << matHandle.handle << " ( " << material.getName() << " )" << std::endl;

	GPUProxyHandle proxyHandle = render::getRenderer()->createMaterialProxy(matInstHandle, shaderProgram);
	createReservedMaterialInstance(matInstHandle, matHandle, proxyHandle, material.getParametersBuffer());

	return matHandle;
}

ResourceHandle ResourcesManager::reserveMaterial()
{
	if (materialHandleCounter > MAX_RESOURCES)
	{
		std::cout << "ERROR : Max material resources reached" << std::endl;
		return ResourceHandle::invalid;
	}

	ResourceHandle handle(materialHandleCounter);
	materialHandleCounter++;
	return handle;
}

ResourceHandle ResourcesManager::reserveMaterialInstance()
{
	if (materialInstanceHandleCounter > MAX_MATINSTANCES)
	{
		std::cout << "ERROR : Max material resources reached" << std::endl;
		return ResourceHandle::invalid;
	}

	ResourceHandle handle(materialInstanceHandleCounter);
	materialInstanceHandleCounter++;
	return handle;
}

void ResourcesManager::createReservedMaterialInstance(ResourceHandle inMaterialInstanceHandle, ResourceHandle inParentHandle, GPUProxyHandle inProxyHandle, const BlockAllocator& inDefaultParametersBuffer)
{
	MaterialInstance& materialInstance = materialInstances.emplace_back(inParentHandle, inProxyHandle, inDefaultParametersBuffer);
	materialInstancesLookup.insert({ inMaterialInstanceHandle, &materialInstance });
	std::cout << "INFO : Created material " << inMaterialInstanceHandle.handle << std::endl;
}

ResourceHandle ResourcesManager::createMaterialInstance(const Material* inMaterial, ResourceHandle inMaterialHandle)
{
	ResourceHandle matInstanceHandle = reserveMaterialInstance();
	if (!matInstanceHandle.isValid())
	{
		return matInstanceHandle;
	}

	GPUProxyHandle proxyHandle = render::getRenderer()->createMaterialProxy(matInstanceHandle, inMaterial->getShaderProgram());
	createReservedMaterialInstance(matInstanceHandle, inMaterialHandle, proxyHandle, inMaterial->getParametersBuffer());
	return matInstanceHandle;
}

//
Model* ResourcesManager::getModel(ResourceHandle handle)
{
	assert(handle.isValid());
	return modelsLookup.at(handle);
}

const Model* ResourcesManager::getModel(ResourceHandle handle) const
{
	assert(handle.isValid());
	return modelsLookup.at(handle);
}

Texture* ResourcesManager::getTexture(ResourceHandle handle)
{
	assert(handle.isValid());
	return texturesLookup.at(handle);
}

const Texture* ResourcesManager::getTexture(ResourceHandle handle) const
{
	assert(handle.isValid());
	return texturesLookup.at(handle);
}

Material* ResourcesManager::getMaterial(ResourceHandle handle)
{
	assert(handle.isValid());
	return materialsLookup.at(handle);
}

const Material* ResourcesManager::getMaterial(ResourceHandle handle) const
{
	assert(handle.isValid());
	return materialsLookup.at(handle);
}

MaterialInstance* ResourcesManager::getMaterialInstance(ResourceHandle handle)
{
	assert(handle.isValid());
	return materialInstancesLookup.at(handle);
}

const MaterialInstance* ResourcesManager::getMaterialInstance(ResourceHandle handle) const
{
	assert(handle.isValid());
	return materialInstancesLookup.at(handle);
}