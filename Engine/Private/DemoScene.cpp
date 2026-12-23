#include "DemoScene.h"

#include <array>

#include "ECS/ComponentManager.h"
#include "ECS/Entity.h"
#include "ECS/HierarchyHelper.h"
#include "Core/Engine.h"
#include "Core/FileSystem.h"
#include "Core/ResourceHandle.h"
#include "Core/ResourcesManager.h"
#include "Core/Scene.h"
#include "Platform/InputManager.h"
#include "Platform/Platform.h"
#include "Render/Color.h"
#include "Render/Debug/DebugShapeSubRenderer.h"
#include "Render/Renderer.h"

namespace
{
	const std::array<std::string, 10> animals[] =
	{
		"Models/kenney-cube-pets/animal-bee.obj",
		"Models/kenney-cube-pets/animal-caterpillar.obj",
		"Models/kenney-cube-pets/animal-crab.obj",
		"Models/kenney-cube-pets/animal-koala.obj",
		"Models/kenney-cube-pets/animal-pig.obj",
		"Models/kenney-cube-pets/animal-beaver.obj",
		"Models/kenney-cube-pets/animal-elephant.obj",
		"Models/kenney-cube-pets/animal-panda.obj",
		"Models/kenney-cube-pets/animal-polar.obj",
		"Models/kenney-cube-pets/animal-tiger.obj"
	};

	float getRandomFloat(float inMin, float inMax)
	{
		float random = (float)(rand()) / (float)(RAND_MAX);
		return random * (inMax - inMin) + inMin;
	}

	ResourceHandle getRandomAnimalModel()
	{
		const size_t index = rand() % animals->size();
		const std::string animalModel = File::getResourcesDir() + animals->at(index);
		return engine::getResources()->loadModel(animalModel);
	}

	glm::vec3 getRandomAnimalSpawnPosition()
	{
		return glm::vec3(getRandomFloat(-3, 3), getRandomFloat(-3, 3), getRandomFloat(-3, 3));
	}

	Entity createScenePivot(Scene& inScene
		, ResourceHandle inModel
		, ResourceHandle inMaterial)
	{
		//const float boundingSphereRadius = 1.0f;

		//Entity entity = inScene.createRenderedModel(inModel
		//	, inShader
		//	, glm::vec3(0.0f, 0.0f, -1.0f)
		//	, glm::quat(glm::radians(glm::vec3(45, 45, 45)))
		//	, glm::vec3(0.4f, 0.4f, 0.4f));

		//inScene.addRigidbodyTo(entity
		//	, glm::vec3(0.0f, 0.0f, 0.0f)
		//	, glm::vec3(15.0f, 15.0f, 15.0f));

		//return entity;
		return Entity();
	}

	std::vector<Entity> createSceneCubes(Scene& inScene
		, ResourceHandle inModel
		, ResourceHandle inMaterial
		, Entity inParentEntity)
	{
		std::vector<Entity> entities;
		const int N = 10;

		glm::vec3 cubePositions[] = {
			glm::vec3(1.5f,  -3.2f,  0.3f),
			glm::vec3(2.0f,  5.0f, -15.0f),
			glm::vec3(-1.5f, -2.2f, -2.5f),
			glm::vec3(-3.8f, -2.0f, -12.3f),
			glm::vec3(2.4f, -0.4f, -3.5f),
			glm::vec3(-1.7f,  3.0f, -7.5f),
			glm::vec3(1.3f, -2.0f, -2.5f),
			glm::vec3(1.5f,  2.0f, -2.5f),
			glm::vec3(1.5f,  0.2f, -1.5f),
			glm::vec3(-1.3f,  1.0f, -1.5f)
		};

		glm::vec3 cubeRotations[] = {
			glm::vec3(1, 1, 1),
			glm::vec3(0, 15, 50),
			glm::vec3(75, 20, 250),
			glm::vec3(10, 63, 84),
			glm::vec3(120, 0, 3),
			glm::vec3(14, 20, 1),
			glm::vec3(196, 178, 0),
			glm::vec3(0, 0, 0),
			glm::vec3(0, 50, 0),
			glm::vec3(0, 0, 105)
		};

		glm::vec3 cubeScales[] = {
			glm::vec3(1.0f,  1.0f, 1.0f),
			glm::vec3(0.5f,  1.0f, 1.0f),
			glm::vec3(1.0f,  0.5f, 1.0f),
			glm::vec3(1.0f,  1.0f, 0.5f),
			glm::vec3(0.7f,  1.0f, 1.0f),
			glm::vec3(1.0f,  0.7f, 1.0f),
			glm::vec3(1.0f,  1.0f, 1.0f),
			glm::vec3(0.3f,  1.0f, 1.0f),
			glm::vec3(1.0f,  1.0f, 1.0f),
			glm::vec3(1.0f,  1.0f, 0.3f)
		};

		glm::vec3 cubeColors[] = {
			color::white,
			color::white,
			color::white,
			color::white,
			color::white,
			color::white,
			color::white,
			color::white,
			color::white,
			color::white
		};

		const float boundingSphereRadius = 1.0f;

		HierarchyComponent* parentHierarchy = inScene.getHierarchyComponents().get(inParentEntity);
		assert(parentHierarchy);

		for (size_t i = 0; i < N; ++i)
		{
			//glm::quat rotation = glm::quat(glm::radians(cubeRotations[i]));

			//Entity cube = inScene.createRenderedModel(inModel
			//	, inShader
			//	, cubePositions[i]
			//	, rotation
			//	, cubeScales[i]
			//	, parentHierarchy);

			//MeshRendererComponent* meshRenderer = inScene.getMeshRendererComponents().get(cube);
			//meshRenderer->shaderParameters.addVec3("material.objectColor", cubeColors[i]);

			//entities.push_back(cube);
		}

		return entities;
	}

	void createSceneLights(Scene& inScene
		, ResourceHandle inModel
		, ResourceHandle inMaterial)
	{
		//glm::vec3 lightScale(0.2f);
		//glm::quat lightRotation = glm::quat(glm::radians(glm::vec3(45, 0, 0)));

		//Entity directionalLightID = inScene.createRenderedModel(inModel
		//	, inShader
		//	, glm::vec3(0, 0, 0)
		//	, lightRotation
		//	, lightScale);

		//glm::vec3 directionalLightColor(glm::vec3(1, 1, 1));

		//MeshRendererComponent* directionalLightMeshRenderer = inScene.getMeshRendererComponents().get(directionalLightID);
		//directionalLightMeshRenderer->shaderParameters.addTexture("material.diffuse", 0);
		//directionalLightMeshRenderer->shaderParameters.addTexture("material.specular", 0);
		//directionalLightMeshRenderer->shaderParameters.addVec3("material.objectColor", directionalLightColor);

		//DirectionalLightComponent* directionalLightComponent = inScene.addDirectionalLightTo(directionalLightID
		//	, directionalLightColor
		//	, 0.5f);

		//Entity pointLights[MAX_POINT_LIGHTS];

		//glm::vec3 pointLightPositions[] = {
		//	glm::vec3(0.7f,  -1.0f,  0.0f),
		//	glm::vec3(0.0f,  1.0f,  0.0f),
		//	glm::vec3(-2.0f,  3.0f, -5.0f)
		//};

		//glm::vec3 pointLightColors[] = {
		//	color::red,
		//	color::green,
		//	color::blue
		//};

		//for (size_t i = 0; i < MAX_POINT_LIGHTS; ++i)
		//{
		//	Entity pointLightID = inScene.createRenderedModel(inModel
		//		, inShader
		//		, pointLightPositions[i]
		//		, glm::quat()
		//		, lightScale);

		//	MeshRendererComponent* pointLightMeshRenderer = inScene.getMeshRendererComponents().get(pointLightID);
		//	pointLightMeshRenderer->shaderParameters.addTexture("material.diffuse", 0);
		//	pointLightMeshRenderer->shaderParameters.addTexture("material.specular", 0);
		//	pointLightMeshRenderer->shaderParameters.addVec3("material.objectColor", pointLightColors[i]);

		//	PointLightComponent* pointLight = inScene.addPointLightTo(pointLightID
		//		, pointLightColors[i]
		//		, 3.0f /* intensity */
		//		, 1.0f /* constant */
		//		, 0.5f /* linear */
		//		, 0.2f /* quadratic */);

		//	pointLights[i] = pointLightID;
		//}
	}
}

namespace demoScene
{
	void loadAxis(Scene& inScene, float inLength)
	{
		render::getRenderer()->getDebugShapeSubRenderer().addLine({ 0, 0, 0 }, { inLength, 0, 0 }, 5.0f, color::red);
		render::getRenderer()->getDebugShapeSubRenderer().addLine({ 0, 0, 0 }, { 0, inLength, 0 }, 5.0f, color::green);
		render::getRenderer()->getDebugShapeSubRenderer().addLine({ 0, 0, 0 }, { 0, 0, inLength }, 5.0f, color::blue);

		render::getRenderer()->getDebugShapeSubRenderer().addSphere({ 0, 0, 0 }, { 0, 0, 0}, inLength, color::yellow);
	}

	void loadPrimitivesDemo(Scene& inScene)
	{
		ZoneScoped;

		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 0, 0, 0 }, 3, color::red);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 0, 0, -1 }, 5, color::green);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 0, 0, -2 }, 7, color::blue);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 0, 0, -3 }, 9, color::white);

		render::getRenderer()->getDebugShapeSubRenderer().addLine({ 1, 0, 0 }, { 1, 1, 0 }, 1.0f, color::red);
		render::getRenderer()->getDebugShapeSubRenderer().addLine({ 1, 0, -1 }, { 1, 1, -1 }, 1.0f, color::green);
		render::getRenderer()->getDebugShapeSubRenderer().addLine({ 1, 0, -2 }, { 1, 1, -2 }, 1.0f, color::blue);
		render::getRenderer()->getDebugShapeSubRenderer().addLine({ 1, 0, -3 }, { 1, 1, -3 }, 1.0f, color::white);

		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 3, 0.5f, 0 }, 3, color::red);
		render::getRenderer()->getDebugShapeSubRenderer().addSphere({ 3, 0.5f, 0 }, { 0, 0, 0 }, 0.125f, color::red);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 3, 0.5f, -1 }, 3, color::green);
		render::getRenderer()->getDebugShapeSubRenderer().addSphere({ 3, 0.5f, -1 }, { 45, 0, 0 }, 0.25f, color::green);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 3, 0.5f, -2 }, 3, color::blue);
		render::getRenderer()->getDebugShapeSubRenderer().addSphere({ 3, 0.5f, -2 }, { 0, 45, 0 }, 0.375f, color::blue);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 3, 0.5f, -3 }, 3, color::white);
		render::getRenderer()->getDebugShapeSubRenderer().addSphere({ 3, 0.5f, -3 }, { 0, 0, 45 }, 0.5f, color::white);

		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 5, 0.5f, 0 }, 3, color::red);
		render::getRenderer()->getDebugShapeSubRenderer().addBox({ 5, 0.5f, 0 }, { 0, 0, 0 }, { 1, 1, 1 }, color::red);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 5, 0.5f, -1 }, 3, color::green);
		render::getRenderer()->getDebugShapeSubRenderer().addBox({ 5, 0.5f, -1 }, { 45, 0, 0 }, { 0.25, 0.5f, 0.25f }, color::green);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 5, 0.5f, -2 }, 3, color::blue);
		render::getRenderer()->getDebugShapeSubRenderer().addBox({ 5, 0.5f, -2 }, { 0, 45, 0 }, { 0.75f, 0.5f, 1.0f }, color::blue);
		render::getRenderer()->getDebugShapeSubRenderer().addPoint({ 5, 0.5f, -3 }, 3, color::white);
		render::getRenderer()->getDebugShapeSubRenderer().addBox({ 5, 0.5f, -3 }, { 0, 0, 45 }, { 0.5f, 1, 0.25f }, color::white);
	}

	void loadCubesDemo(Scene& inScene)
	{
		ZoneScoped;

		const std::string containerPath = File::getResourcesDir() + "Textures/container2.png";
		const std::string containerSpecularPath = File::getResourcesDir() + "Textures/container2_specular.png";
		ResourceHandle containerTexture = engine::getResources()->loadTexture(containerPath, "diffuse");
		ResourceHandle containerSpecularTexture = engine::getResources()->loadTexture(containerSpecularPath, "specular");

		std::vector<Vertex> vertices = static_mesh::getCube();
		std::vector<uint16_t> indices;
		std::vector<ResourceHandle> textures = { containerTexture, containerSpecularTexture };
		Mesh mesh(std::move(vertices), std::move(indices));

		std::vector<Mesh> meshes;
		meshes.push_back(std::move(mesh));

		ResourceHandle cubeModel = engine::getResources()->createModel(std::move(meshes), "cube");

		Renderer* renderer = render::getRenderer();

		Entity parentEntity = createScenePivot(inScene, cubeModel, renderer->getLitMaterial());
		std::vector<Entity> childEntities = createSceneCubes(inScene, cubeModel, renderer->getLitMaterial(), parentEntity);
		createSceneLights(inScene, cubeModel, renderer->getSolidColorMaterial());

		// tmp inputs
		platform::getInputManager().registerKeyCallback(input::EKey::P
			, [scene = &inScene, childEntities, parentEntity](input::EInputState inState, input::EKeyModifier inMods, double inDeltaTime)
			{
				if (inState != input::EInputState::PRESS)
				{
					return;
				}

				for (Entity childEntity : childEntities)
				{
					HierarchyComponent* hierarchy = scene->getHierarchyComponents().get(childEntity);
					if (!hierarchy)
					{
						continue;
					}

					if (EntityFuncs::isEntityValid(hierarchy->parent))
					{
						hierarchyHelper::detach(*scene, hierarchy, EAttachmentRules::KeepWorld);
					}
					else
					{
						HierarchyComponent* parentHierarchy = scene->getHierarchyComponents().get(parentEntity);
						hierarchyHelper::attachTo(*scene, hierarchy, parentHierarchy, EAttachmentRules::KeepWorld);
					}
				}
			});

		platform::getInputManager().registerKeyCallback(input::EKey::O
			, [scene = &inScene, childEntities, parentEntity](input::EInputState inState, input::EKeyModifier inMods, double inDeltaTime)
			{
				if (inState != input::EInputState::PRESS)
				{
					return;
				}

				HierarchyComponent* firstHierarchy = scene->getHierarchyComponents().get(childEntities[0]);
				if (EntityFuncs::isEntityValid(firstHierarchy->parent))
				{
					hierarchyHelper::detach(*scene, firstHierarchy, EAttachmentRules::KeepWorld);
				}
				else
				{
					HierarchyComponent* parentHierarchy = scene->getHierarchyComponents().get(parentEntity);
					hierarchyHelper::attachTo(*scene, firstHierarchy, parentHierarchy, EAttachmentRules::KeepWorld);
				}
			});

		platform::getInputManager().registerKeyCallback(input::EKey::I
			, [scene = &inScene, childEntities, parentEntity](input::EInputState inState, input::EKeyModifier inMods, double inDeltaTime)
			{
				if (inState != input::EInputState::PRESS)
				{
					return;
				}

				std::vector<Entity> parentedEntities;
				for (size_t i = 0; i < scene->getHierarchyComponents().size(); ++i)
				{
					HierarchyComponent* hierarchy = scene->getHierarchyComponents().at(i);
					if (hierarchy && hierarchy->parent)
					{
						parentedEntities.push_back(hierarchy->entity);
					}
				}

				if (parentedEntities.size() == 0)
				{
					return;
				}

				Entity randomEntity = parentedEntities[std::rand() % parentedEntities.size()];
				HierarchyComponent* hierarchy = scene->getHierarchyComponents().get(randomEntity);
				hierarchyHelper::detach(*scene, hierarchy, EAttachmentRules::KeepWorld);
			});
	}

	void loadVulkanDemo(Scene& inScene)
	{
		ZoneScoped;

		ResourceHandle albedo = engine::getResources()->loadTexture(File::getResourcesDir() + "Textures/texture.jpg", "diffuse");

		std::vector<Vertex> vertices = static_mesh::getPlaneVertices();
		std::vector<uint16_t> indices = static_mesh::getPlaneIndices();
		std::vector<ResourceHandle> textures = { albedo };
		Mesh mesh(std::move(vertices), std::move(indices));

		std::vector<Mesh> meshes;
		meshes.push_back(std::move(mesh));

		ResourceHandle planeModel = engine::getResources()->createModel(std::move(meshes), "plane");

		ResourceHandle unlitMat = render::getRenderer()->getUnlitMaterial();

		inScene.createRenderedModel(planeModel
			, unlitMat
			, glm::vec3(0, 0, 0)
			, glm::quat()
			, glm::vec3(1, 1, 1));

		inScene.createRenderedModel(planeModel
			, unlitMat
			, glm::vec3(0, 0, 1)
			, glm::quat()
			, glm::vec3(1, 1, 1));

		inScene.createRenderedModel(planeModel
			, unlitMat
			, glm::vec3(0, 0, -1)
			, glm::quat()
			, glm::vec3(1, 1, 1));
	}

	void loadAnimals(Scene& inScene, unsigned int inTotal, unsigned inRowSize, bool bInRandomAnimal)
	{
		ZoneScoped;

		srand((unsigned int)time(0));
		
		inScene.getCamera().setPosition(glm::vec3(6.508f, 5.24268f, 3.30692f));
		inScene.getCamera().setRotation(-154.026f, -42.2807f);

		if (inTotal % animals->size() != 0 && inTotal <= 0 && inRowSize <= 0 )
		{
			std::cerr << "AnimalTotal must be a multiple of 10 and RowSize > 0" << std::endl;
			return;
		}

		const float totalPerMesh = inTotal / float(animals->size());

		const float floorStart = animals->size() / -2.0f;
		const float rowStart = inRowSize / -2.0f;

		const ResourceHandle unlitMaterialHandle = render::getRenderer()->getUnlitMaterial();
		const Material* unlitMaterial = engine::getResources()->getMaterial(unlitMaterialHandle);

		const ResourceHandle litMaterialHandle = render::getRenderer()->getLitMaterial();
		const Material* litMaterial = engine::getResources()->getMaterial(litMaterialHandle);

		// todo: texture loaded by hand, but loading a model should provide the ability to create a default mat instance
		ResourceHandle textureHandle = engine::getResources()->loadTexture(File::getResourcesDir() + "Models/kenney-cube-pets/Textures/colormap.png", "diffuse");

		struct LoadedAnimal
		{
			ResourceHandle model;
			ResourceHandle material;
		};

		std::vector<LoadedAnimal> loadedAnimals;

		for (size_t i = 0; i < animals->size(); ++i)
		{
			ResourceHandle matInstanceHandle = ResourceHandle::invalid;
			if ((rand() % 2) == 0)
			{
				matInstanceHandle = engine::getResources()->createMaterialInstance(unlitMaterial, unlitMaterialHandle);
			}
			else
			{
				matInstanceHandle = engine::getResources()->createMaterialInstance(litMaterial, litMaterialHandle);
			}

			MaterialInstance* matInstance = matInstance = engine::getResources()->getMaterialInstance(matInstanceHandle);
			matInstance->setTexture("diffuseTexIndex", textureHandle.handle);

			const ResourceHandle modelHandle = engine::getResources()->loadModel(File::getResourcesDir() + animals->at(i));
			loadedAnimals.push_back({ modelHandle, matInstanceHandle });
		}

		for (size_t i = 0; i < animals->size(); ++i)
		{
			size_t index = i;
			if (bInRandomAnimal)
			{
				index = rand() % animals->size();
			}

			const LoadedAnimal& loadedAnimal = loadedAnimals[index];
			
			for (size_t j = 0; j < totalPerMesh; ++j)
			{
				const glm::vec3 position = glm::vec3(rowStart + j % inRowSize, floorStart + i, rowStart + j / inRowSize);
				createAnimal(inScene, loadedAnimal.model, loadedAnimal.material, position);
			}
		}

		//ResourceHandle material = render::getRenderer()->getLitMaterial();
		//ResourceHandle model = engine::getResources()->loadModel(File::getResourcesDir() + animals[0]);
		//createSceneLights(inScene, model, material);

		//render::getRenderer()->getDebugShapeSubRenderer().addBox({ 0, 0, 0 }, { 0, 0, 0 }, { 15, 15, 15 }, color::white);
	}

	void createAnimal(Scene& inScene)
	{
		ResourceHandle unlitMaterialHandle = render::getRenderer()->getUnlitMaterial();
		const Material* material = engine::getResources()->getMaterial(unlitMaterialHandle);
		createAnimal(inScene, getRandomAnimalModel(), material->getDefaultInstance(), getRandomAnimalSpawnPosition());
	}

	void createAnimal(Scene& inScene, ResourceHandle inModel, ResourceHandle inMaterialInstance, const glm::vec3& inPosition)
	{
		ResourceHandle model = inModel;
		const glm::vec3 position = inPosition;
		const glm::quat rotation = glm::quat(glm::radians(glm::vec3(0, 0, 0)));
		const glm::vec3 scale = glm::vec3(0.2f);
		Entity entity = inScene.createRenderedModel(model, inMaterialInstance, position, rotation, scale);

		const float radius = 1;
		const glm::vec3 offset = glm::vec3(0, 0.7f, 0);
		inScene.addSphereColliderTo(entity, radius, offset);

		const glm::vec3 linearVel = glm::normalize(getRandomAnimalSpawnPosition());
		inScene.addRigidbodyTo(entity, linearVel, glm::vec3(0));

		//render::getRenderer()->getDebugShapeSubRenderer().addMovableSphere(entity, color::red);
	}
}