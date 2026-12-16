#pragma once

#include "ECS/Components/DirectionalLightComponent.h"
#include "ECS/Components/HierarchyComponent.h"
#include "ECS/Components/MeshRendererComponent.h"
#include "ECS/Components/PointLightComponent.h"
#include "ECS/Components/RigidbodyComponent.h"
#include "ECS/Components/SphereColliderComponent.h"
#include "ECS/Components/TransformComponent.h"
#include "ECS/ComponentManager.h"
#include "ECS/EntityManager.h"
#include "Render/Camera.h"

class Scene
{
	Camera camera; 
	Camera cameraDebug;

	EntityManager entities;

	ComponentManager<LocalTransformComponent> localTransformComponents;
	ComponentManager<WorldTransformComponent> worldTransformComponents;
	ComponentManager<HierarchyComponent> hierarchyComponents;
	
	ComponentManager<MeshRendererComponent> meshRendererComponents;

	ComponentManager<SphereColliderComponent> sphereColliderComponents;
	ComponentManager<RigidbodyComponent> rigidbodyComponents;

	ComponentManager<DirectionalLightComponent> directionalLightComponents;
	ComponentManager<PointLightComponent> pointLightComponents;

public:
	bool initialize();
	void shutdown();

	Camera& getCamera() { return camera; }
	Camera& getCameraDebug() { return cameraDebug; }

	EntityManager& getEntityManager() { return entities; }
	const EntityManager& getEntityManager() const { return entities; }

	ComponentManager<LocalTransformComponent>& getLocalTransformComponents() { return localTransformComponents; }
	const ComponentManager<LocalTransformComponent>& getLocalTransformComponents() const { return localTransformComponents; }
	ComponentManager<WorldTransformComponent>& getWorldTransformComponents() { return worldTransformComponents; }
	const ComponentManager<WorldTransformComponent>& getWorldTransformComponents() const { return worldTransformComponents; }
	ComponentManager<HierarchyComponent>& getHierarchyComponents() { return hierarchyComponents; }
	const ComponentManager<HierarchyComponent>& getHierarchyComponents() const { return hierarchyComponents; }

	ComponentManager<MeshRendererComponent>& getMeshRendererComponents() { return meshRendererComponents; }
	const ComponentManager<MeshRendererComponent>& getMeshRendererComponents() const { return meshRendererComponents; }

	ComponentManager<SphereColliderComponent>& getSphereColliderComponents() { return sphereColliderComponents; }
	const ComponentManager<SphereColliderComponent>& getSphereColliderComponents() const { return sphereColliderComponents; }

	ComponentManager<RigidbodyComponent>& getRigidbodyComponents() { return rigidbodyComponents; }
	const ComponentManager<RigidbodyComponent>& getRigidbodyComponents() const { return rigidbodyComponents; }

	ComponentManager<DirectionalLightComponent>& getDirectionalLightComponents() { return directionalLightComponents; }
	const ComponentManager<DirectionalLightComponent>& getDirectionalLightComponents() const { return directionalLightComponents; }
	ComponentManager<PointLightComponent>& getPointLightComponents() { return pointLightComponents; }
	const ComponentManager<PointLightComponent>& getPointLightComponents() const { return pointLightComponents; }

public:
	void executeEntityChanges();

	bool raycast(const glm::vec3& inStart, const glm::vec3& inDirection, Entity& outHit) const;

	LocalTransformComponent* addTransformTo(Entity inEntity
		, const glm::vec3& inPosition
		, const glm::quat& inRotation
		, const glm::vec3& inScale
		, HierarchyComponent* inParentHierarchy);

	MeshRendererComponent* addMeshRendererTo(Entity inEntity
		, ResourceHandle inModel
		, ResourceHandle inMaterialInstance);

	SphereColliderComponent* addSphereColliderTo(Entity inEntity
		, float inRadius
		, const glm::vec3& inOffset);

	RigidbodyComponent* addRigidbodyTo(Entity inEntity
		, const glm::vec3& inLinearVelocity
		, const glm::vec3& inAngularVelocity);

	DirectionalLightComponent* addDirectionalLightTo(Entity inEntity
		, const glm::vec3& inColor
		, float inIntensity);

	PointLightComponent* addPointLightTo(Entity inEntity
		, const glm::vec3& inColor
		, float inIntensity
		, float inConstant
		, float inLinear
		, float inQuadratic);

	Entity createRenderedModel(ResourceHandle inModel
		, ResourceHandle inMaterialInstance
		, const glm::vec3& inPosition
		, const glm::quat& inRotation
		, const glm::vec3& inScale
		, HierarchyComponent* inParentHierarchy = nullptr);
};