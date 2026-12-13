#include "FEParticleSystem.h"
using namespace FocalEngine;

#ifdef FOCAL_ENGINE_SHARED
extern "C" __declspec(dllexport) void* GetParticleSystem()
{
	return FEParticleSystem::GetInstancePointer();
}
#endif

FEParticleSystem::FEParticleSystem()
{
	COMPONENTS_TOOL.RegisterComponentToJsonFunction<FEParticleComponent>(ParticleComponentToJson);
	COMPONENTS_TOOL.RegisterComponentFromJsonFunction<FEParticleComponent>(ParticleComponentFromJson);
	COMPONENTS_TOOL.RegisterComponentDuplicateFunction<FEParticleComponent>(DuplicateParticleComponent);
}

FEParticleSystem::~FEParticleSystem() {}

void FEParticleSystem::DuplicateParticleComponent(FEEntity* SourceEntity, FEEntity* TargetEntity)
{
	if (SourceEntity == nullptr || TargetEntity == nullptr || !SourceEntity->HasComponent<FEParticleComponent>())
		return;

	TargetEntity->AddComponent<FEParticleComponent>(SourceEntity->GetComponent<FEParticleComponent>().GetParticleEffect());
}

Json::Value FEParticleSystem::ParticleComponentToJson(FEEntity* Entity)
{
	Json::Value Root;
	if (Entity == nullptr || !Entity->HasComponent<FEParticleComponent>())
	{
		LOG.Add("FEParticleSystem::ParticleComponentToJson Entity is nullptr or does not have FEParticleComponent", "FE_LOG_ECS", FE_LOG_WARNING);
		return Root;
	}

	FEParticleEffect* ParticleEffect = Entity->GetComponent<FEParticleComponent>().GetParticleEffect();
	if (ParticleEffect == nullptr)
	{
		Root["ParticleEffectID"] = "none";
		return Root;
	}

	Root["ParticleEffectID"] = UNIQUE_ID.ToString(ParticleEffect->GetID());
	return Root;
}

void FEParticleSystem::ParticleComponentFromJson(FEEntity* Entity, const Json::Value& Root)
{
	if (Entity == nullptr)
	{
		LOG.Add("FEParticleSystem::ParticleComponentFromJson Entity is nullptr", "FE_LOG_ECS", FE_LOG_WARNING);
		return;
	}

	if (!Entity->HasComponent<FEParticleComponent>() && !Entity->AddComponent<FEParticleComponent>())
		return;

	FEParticleEffect* ParticleEffect = RESOURCE_MANAGER.GetParticleEffect(UNIQUE_ID.FromString(Root["ParticleEffectID"].asString()));
	Entity->GetComponent<FEParticleComponent>().SetParticleEffect(ParticleEffect);
}