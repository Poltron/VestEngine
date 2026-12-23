#pragma once

#include <unordered_map>
#include <vector>

#include "Core/ResourceHandle.h"
#include "Core/Resources/Model.h"
#include "Core/Resources/Material.h"
#include "Core/Resources/MaterialInstance.h"
#include "Core/Resources/Texture.h"

#define MAX_RESOURCES 10
#define MAX_MATINSTANCES 100

class ResourcesManager final
{
	// note : vector is temporary, currently unsafe if vector is reallocated since lookup table is not updated
	uint32_t textureHandleCounter = 0;
	std::unordered_map<ResourceHandle, Texture*> texturesLookup;
	std::vector<Texture> textures;

	uint32_t modelHandleCounter = 0;
	std::unordered_map<ResourceHandle, Model*> modelsLookup;
	std::vector<Model> models;

	uint32_t materialHandleCounter = 0;
	std::unordered_map<ResourceHandle, Material*> materialsLookup;
	std::vector<Material> materials;
	
	uint32_t materialInstanceHandleCounter = 0;
	std::unordered_map<ResourceHandle, MaterialInstance*> materialInstancesLookup;
	std::vector<MaterialInstance> materialInstances;

public:
	ResourcesManager();
	~ResourcesManager();

	Texture* getTexture(ResourceHandle handle);
	const Texture* getTexture(ResourceHandle handle) const;
	ResourceHandle loadTexture(std::string inPath, std::string inType);

	Model* getModel(ResourceHandle handle);
	const Model* getModel(ResourceHandle handle) const;
	ResourceHandle loadModel(std::string inPath);
	ResourceHandle createModel(std::vector<Mesh>&& inMeshes, std::string inName);

	Material* getMaterial(ResourceHandle handle);
	const Material* getMaterial(ResourceHandle handle) const;
	ResourceHandle loadMaterial(std::string inPath);

	MaterialInstance* getMaterialInstance(ResourceHandle handle);
	const MaterialInstance* getMaterialInstance(ResourceHandle handle) const;
	ResourceHandle createMaterialInstance(const Material* inMaterial, ResourceHandle inMaterialHandle);

private:
	ResourceHandle reserveMaterial();
	ResourceHandle reserveMaterialInstance();
	void createReservedMaterialInstance(ResourceHandle inMaterialInstanceHandle, ResourceHandle inParentHandle, GPUProxyHandle inProxyHandle, const BlockAllocator& inDefaultParametersBuffer);
};

