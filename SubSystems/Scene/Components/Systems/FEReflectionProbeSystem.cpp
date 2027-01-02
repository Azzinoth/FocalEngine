#include "FEReflectionProbeSystem.h"
using namespace FocalEngine;

#ifdef FOCAL_ENGINE_SHARED
extern "C" __declspec(dllexport) void* GetReflectionProbeSystem()
{
	return FEReflectionProbeSystem::GetInstancePointer();
}
#endif

FEReflectionProbeSystem::FEReflectionProbeSystem()
{
	SCENE_MANAGER.RegisterOnComponentDestroyCallback<FEReflectionProbeComponent>(OnMyComponentDestroy);
	COMPONENTS_TOOL.RegisterComponentToJsonFunction<FEReflectionProbeComponent>(ReflectionProbeComponentToJson);
	COMPONENTS_TOOL.RegisterComponentFromJsonFunction<FEReflectionProbeComponent>(ReflectionProbeComponentFromJson);
	COMPONENTS_TOOL.RegisterComponentDuplicateFunction<FEReflectionProbeComponent>(DuplicateReflectionProbeComponent);
}

FEReflectionProbeSystem::~FEReflectionProbeSystem() {}

void FEReflectionProbeSystem::OnMyComponentDestroy(FEEntity* Entity, bool bIsSceneClearing)
{
	if (Entity == nullptr || !Entity->HasComponent<FEReflectionProbeComponent>())
		return;

	FEReflectionProbeComponent& ReflectionProbeComponent = Entity->GetComponent<FEReflectionProbeComponent>();
	delete ReflectionProbeComponent.CubeTexture;
	ReflectionProbeComponent.CubeTexture = nullptr;
}

void FEReflectionProbeSystem::DuplicateReflectionProbeComponent(FEEntity* SourceEntity, FEEntity* TargetEntity)
{
	if (SourceEntity == nullptr || TargetEntity == nullptr)
		return;

	if (!SourceEntity->HasComponent<FEReflectionProbeComponent>())
		return;

	// Every probe has its own cube texture, so it is not copied.
	if (TargetEntity->AddComponent<FEReflectionProbeComponent>())
		TargetEntity->GetComponent<FEReflectionProbeComponent>().SetIntensity(SourceEntity->GetComponent<FEReflectionProbeComponent>().GetIntensity());
}

Json::Value FEReflectionProbeSystem::ReflectionProbeComponentToJson(FEEntity* Entity)
{
	Json::Value Root;
	if (Entity == nullptr || !Entity->HasComponent<FEReflectionProbeComponent>())
	{
		LOG.Add("FEReflectionProbeSystem::ReflectionProbeComponentToJson Entity is nullptr or does not have FEReflectionProbeComponent", "FE_LOG_ECS", FE_LOG_WARNING);
		return Root;
	}

	Root["Intensity"] = Entity->GetComponent<FEReflectionProbeComponent>().GetIntensity();
	return Root;
}

void FEReflectionProbeSystem::ReflectionProbeComponentFromJson(FEEntity* Entity, const Json::Value& Root)
{
	if (Entity == nullptr)
	{
		LOG.Add("FEReflectionProbeSystem::ReflectionProbeComponentFromJson Entity is nullptr", "FE_LOG_ECS", FE_LOG_WARNING);
		return;
	}

	Entity->AddComponent<FEReflectionProbeComponent>();
	Entity->GetComponent<FEReflectionProbeComponent>().SetIntensity(Root["Intensity"].asFloat());
}