#include "Core/ResourcesManager.h"

#include "Render/Renderer.h"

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
	ResourceHandle matHandle = reserveMaterial();
	if (!matHandle.isValid())
	{
		return matHandle;
	}

	ResourceHandle matInstHandle = reserveMaterialInstance();
	if (!matInstHandle.isValid())
	{
		return matInstHandle;
	}

	Material& material = materials.emplace_back(std::move(inPath), matInstHandle);
	materialsLookup.insert({ matHandle, &material });
	std::cout << "INFO : Loaded material " << matHandle.handle << " ( " << material.getName() << " )" << std::endl;

	createReservedMaterialInstance(&material, matHandle, matInstHandle);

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

void ResourcesManager::createReservedMaterialInstance(const Material* inMaterial, ResourceHandle inMaterialHandle, ResourceHandle inMaterialInstanceHandle)
{
	MaterialInstance& materialInstance = materialInstances.emplace_back(inMaterial, inMaterialHandle);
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

	createReservedMaterialInstance(inMaterial, inMaterialHandle, matInstanceHandle);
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