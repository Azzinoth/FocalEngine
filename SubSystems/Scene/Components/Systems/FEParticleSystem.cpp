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

void FEParticleSystem::Update(const double DeltaTime)
{
	// DeltaTime comes in milliseconds, a long pause (breakpoint, loading) is clamped to 0.1 s.
	const float DeltaTimeInSeconds = std::min(static_cast<float>(DeltaTime / 1000.0), 0.1f);

	std::vector<FEScene*> ActiveScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::Active | FESceneFlag::Renderable);
	for (FEScene* Scene : ActiveScenes)
	{
		std::vector<FEUUID> EntitiesWithParticleComponent = Scene->GetEntityIDListWithComponent<FEParticleComponent>();
		for (const FEUUID& EntityID : EntitiesWithParticleComponent)
		{
			FEEntity* Entity = Scene->GetEntity(EntityID);
			if (Entity == nullptr || !Entity->HasComponent<FEParticleComponent>())
				continue;

			IndividualUpdate(Entity, DeltaTimeInSeconds);
		}
	}
}

void FEParticleSystem::IndividualUpdate(FEEntity* Entity, const float DeltaTime)
{
	FEParticleComponent& ParticleComponent = Entity->GetComponent<FEParticleComponent>();
	FEParticleEffect* ParticleEffect = ParticleComponent.GetParticleEffect();
	if (ParticleEffect == nullptr)
		return;

	auto PoolIterator = ParticleComponent.EmitterPools.begin();
	while (PoolIterator != ParticleComponent.EmitterPools.end())
	{
		if (ParticleEffect->GetEmitterByID(PoolIterator->first) == nullptr)
		{
			PoolIterator = ParticleComponent.EmitterPools.erase(PoolIterator);
		}
		else
		{
			PoolIterator++;
		}
	}

	const glm::vec3 EmitterPosition = Entity->GetComponent<FETransformComponent>().GetPosition(FE_WORLD_SPACE);
	ParticleComponent.PlaybackTime += DeltaTime;

	for (size_t i = 0; i < ParticleEffect->GetEmitterCount(); i++)
	{
		FEParticleEmitter* Emitter = ParticleEffect->GetEmitter(i);
		UpdatePool(ParticleComponent.EmitterPools[Emitter->ID], *Emitter, EmitterPosition, DeltaTime);
	}
}

void FEParticleSystem::UpdatePool(FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::vec3& EmitterPosition, const float DeltaTime)
{
	if (Pool.GetCapacity() != Emitter.MaxParticleCount)
		Pool.SetCapacity(Emitter.MaxParticleCount);

	size_t i = 0;
	while (i < Pool.AliveCount)
	{
		Pool.Ages[i] += DeltaTime;
		if (Pool.Ages[i] >= Pool.Lifetimes[i])
		{
			Pool.RemoveParticle(i);
			continue;
		}

		Pool.Velocities[i] += Emitter.Acceleration * DeltaTime;
		Pool.Positions[i] += Pool.Velocities[i] * DeltaTime;
		i++;
	}

	Pool.SpawnAccumulator += Emitter.SpawnRate * DeltaTime;
	while (Pool.SpawnAccumulator >= 1.0f)
	{
		Pool.AddParticle(EmitterPosition, Emitter.StartVelocity, Emitter.ParticleLifetime, Pool.NextSeed++);
		Pool.SpawnAccumulator -= 1.0f;
	}
}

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