#include "FEParticleSystem.h"
#include "../../Renderer/FERenderer.h"
#include "../../Core/FERandom.h"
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

	ParticleShader = RESOURCE_MANAGER.CreateShader("FEParticleShader", RESOURCE_MANAGER.LoadGLSL((RESOURCE_MANAGER.EngineFolder + "CoreExtensions//StandardMaterial//ParticleMaterial//FE_Particle_VS.glsl")).c_str(),
																	   RESOURCE_MANAGER.LoadGLSL((RESOURCE_MANAGER.EngineFolder + "CoreExtensions//StandardMaterial//ParticleMaterial//FE_Particle_FS.glsl")).c_str(),
																	   nullptr, nullptr, nullptr, nullptr,
																	   FEEngineResourceIDs::ParticleShader);
	RESOURCE_MANAGER.SetTagInternal(ParticleShader, ENGINE_RESOURCE_TAG);
}

FEParticleSystem::~FEParticleSystem() {}

static const uint32_t RandomValueOfLifetime = 0;
static const uint32_t RandomValueOfSpeed = 1;
static const uint32_t RandomValueOfAngleFromAxis = 2;
static const uint32_t RandomValueOfAngleAroundAxis = 3;
static const uint32_t RandomValueOfFirstShapeCoordinate = 4;
static const uint32_t RandomValueOfSecondShapeCoordinate = 5;
static const uint32_t RandomValueOfThirdShapeCoordinate = 6;

static glm::vec3 GetDirectionOrUp(const glm::vec3& Vector)
{
	return glm::length(Vector) > 0.0f ? glm::normalize(Vector) : glm::vec3(0.0f, 1.0f, 0.0f);
}

// Two directions that are perpendicular to the axis and to each other.
static void GetPerpendicularDirections(const glm::vec3& AxisDirection, glm::vec3& Tangent, glm::vec3& Bitangent)
{
	const glm::vec3 HelperDirection = std::abs(AxisDirection.y) < 0.99f ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
	Tangent = glm::normalize(glm::cross(HelperDirection, AxisDirection));
	Bitangent = glm::cross(AxisDirection, Tangent);
}

// Directions are spread evenly over the cap of the cone, not bunched near its axis.
static glm::vec3 GetDirectionInCone(const glm::vec3& Axis, const float SpreadAngle, const float RandomNumberForAngleFromAxis, const float RandomNumberForAngleAroundAxis)
{
	const glm::vec3 AxisDirection = GetDirectionOrUp(Axis);
	glm::vec3 Tangent, Bitangent;
	GetPerpendicularDirections(AxisDirection, Tangent, Bitangent);

	const float CosineOfAngleFromAxis = glm::mix(1.0f, std::cos(glm::radians(SpreadAngle)), RandomNumberForAngleFromAxis);
	const float SineOfAngleFromAxis = std::sqrt(std::max(0.0f, 1.0f - CosineOfAngleFromAxis * CosineOfAngleFromAxis));
	const float AngleAroundAxis = glm::radians(360.0f * RandomNumberForAngleAroundAxis);

	return AxisDirection * CosineOfAngleFromAxis + (Tangent * std::cos(AngleAroundAxis) + Bitangent * std::sin(AngleAroundAxis)) * SineOfAngleFromAxis;
}

// Offsets are spread evenly over the volume of an emission shape.
static glm::vec3 GetRandomOffsetInShape(const FEParticleEmitter& Emitter, const uint32_t Seed)
{
	if (Emitter.EmissionShape == FEParticleEmissionShape::Point)
		return glm::vec3(0.0f);

	const float FirstRandomNumber = FERandom::GetRandomNumberFromSeed(Seed, RandomValueOfFirstShapeCoordinate);
	const float SecondRandomNumber = FERandom::GetRandomNumberFromSeed(Seed, RandomValueOfSecondShapeCoordinate);
	const float ThirdRandomNumber = FERandom::GetRandomNumberFromSeed(Seed, RandomValueOfThirdShapeCoordinate);

	switch (Emitter.EmissionShape)
	{
		case FEParticleEmissionShape::Sphere:
			return GetDirectionInCone(glm::vec3(0.0f, 1.0f, 0.0f), 180.0f, SecondRandomNumber, ThirdRandomNumber) * Emitter.ShapeRadius * std::cbrt(FirstRandomNumber);

		case FEParticleEmissionShape::Box:
			return (glm::vec3(FirstRandomNumber, SecondRandomNumber, ThirdRandomNumber) - glm::vec3(0.5f)) * Emitter.ShapeBoxSize;

		case FEParticleEmissionShape::Disc:
		{
			glm::vec3 Tangent, Bitangent;
			GetPerpendicularDirections(GetDirectionOrUp(Emitter.StartDirection), Tangent, Bitangent);
			const float AngleAroundCenter = glm::radians(360.0f * SecondRandomNumber);
			return (Tangent * std::cos(AngleAroundCenter) + Bitangent * std::sin(AngleAroundCenter)) * Emitter.ShapeRadius * std::sqrt(FirstRandomNumber);
		}

		default:
			return glm::vec3(0.0f);
	}
}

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

			IndividualUpdate(Entity, DeltaTimeInSeconds * Entity->GetComponent<FEParticleComponent>().PlaybackSpeed);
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

	const glm::mat4 EmitterWorldMatrix = Entity->GetComponent<FETransformComponent>().GetWorldMatrix();
	ParticleComponent.PlaybackTime += DeltaTime;

	for (size_t i = 0; i < ParticleEffect->GetEmitterCount(); i++)
	{
		FEParticleEmitter* Emitter = ParticleEffect->GetEmitter(i);
		FEParticlePool& Pool = ParticleComponent.EmitterPools[Emitter->ID];
		UpdatePool(Pool, *Emitter, EmitterWorldMatrix, DeltaTime);

		if (bDebugDrawEnabled)
			DebugDrawPool(Pool);
	}
}

void FEParticleSystem::UpdatePool(FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::mat4& EmitterWorldMatrix, const float DeltaTime)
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
		const uint32_t Seed = Pool.NextSeed++;
		const glm::vec3 OffsetInShape = GetRandomOffsetInShape(Emitter, Seed);
		const float Lifetime = FERandom::GetRandomNumberInRange(Seed, RandomValueOfLifetime, Emitter.MinParticleLifetime, Emitter.MaxParticleLifetime);
		const float Speed = FERandom::GetRandomNumberInRange(Seed, RandomValueOfSpeed, Emitter.MinStartSpeed, Emitter.MaxStartSpeed);

		const bool bOffsetIsDirection = Emitter.bVelocityAwayFromShapeCenter && glm::length(OffsetInShape) > 0.0f;
		const glm::vec3 Direction = GetDirectionInCone(bOffsetIsDirection ? OffsetInShape : Emitter.StartDirection, Emitter.SpreadAngle,
													   FERandom::GetRandomNumberFromSeed(Seed, RandomValueOfAngleFromAxis),
													   FERandom::GetRandomNumberFromSeed(Seed, RandomValueOfAngleAroundAxis));

		// Shape and direction follow position, rotation and scale of the entity, speed does not depend on its scale.
		const glm::vec3 SpawnPosition = glm::vec3(EmitterWorldMatrix * glm::vec4(OffsetInShape, 1.0f));
		const glm::vec3 WorldDirection = GetDirectionOrUp(glm::mat3(EmitterWorldMatrix) * Direction);

		Pool.AddParticle(SpawnPosition, WorldDirection * Speed, Lifetime, Seed);
		Pool.SpawnAccumulator -= 1.0f;
	}
}

void FEParticleSystem::DebugDrawPool(const FEParticlePool& Pool)
{
	const glm::vec3 LineColor = glm::vec3(1.0f, 0.61f, 0.72f);
	const float LineWidth = 0.2f;
	const float SecondsOfPathPerLine = 0.05f;
	const float ShortestLineLength = 0.05f;

	for (size_t i = 0; i < Pool.AliveCount; i++)
	{
		glm::vec3 LineOffset = Pool.Velocities[i] * SecondsOfPathPerLine;
		const float LineLength = glm::length(LineOffset);
		if (LineLength < ShortestLineLength)
			LineOffset = LineLength > 0.0f ? LineOffset * (ShortestLineLength / LineLength) : glm::vec3(0.0f, ShortestLineLength, 0.0f);

		RENDERER.DebugDrawLine(FELine(Pool.Positions[i], Pool.Positions[i] + LineOffset, LineColor, LineWidth));
	}
}

bool FEParticleSystem::IsDebugDrawEnabled() const
{
	return bDebugDrawEnabled;
}

void FEParticleSystem::SetDebugDrawEnabled(const bool NewValue)
{
	bDebugDrawEnabled = NewValue;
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