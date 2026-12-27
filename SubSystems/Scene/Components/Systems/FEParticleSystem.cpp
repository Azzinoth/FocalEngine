#include "FEParticleSystem.h"
#include "../../Renderer/FERenderer.h"
#include "../../Core/FENoise.h"
#include "../../Core/FERandom.h"
#include <bit>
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

	InitializeRenderingBuffers();
}

FEParticleSystem::~FEParticleSystem() {}

void FEParticleSystem::InitializeRenderingBuffers()
{
	// Corners of a quad as a triangle strip, the same for every particle.
	const float QuadCorners[] = {
		-1.0f, -1.0f,
		 1.0f, -1.0f,
		-1.0f,  1.0f,
		 1.0f,  1.0f
	};

	FE_GL_ERROR(glGenVertexArrays(1, &ParticleVAO));
	FE_GL_ERROR(glBindVertexArray(ParticleVAO));

	FE_GL_ERROR(glGenBuffers(1, &QuadCornerBuffer));
	FE_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, QuadCornerBuffer));
	FE_GL_ERROR(glBufferData(GL_ARRAY_BUFFER, sizeof(QuadCorners), QuadCorners, GL_STATIC_DRAW));
	FE_GL_ERROR(glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), nullptr));
	FE_GL_ERROR(glEnableVertexAttribArray(0));

	// Divisor 1: these inputs move to the next element once per particle, not once per corner.
	FE_GL_ERROR(glGenBuffers(1, &InstanceBuffer));
	FE_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, InstanceBuffer));
	FE_GL_ERROR(glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(FEParticleInstanceData), reinterpret_cast<void*>(offsetof(FEParticleInstanceData, PositionAndSize))));
	FE_GL_ERROR(glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(FEParticleInstanceData), reinterpret_cast<void*>(offsetof(FEParticleInstanceData, Color))));
	FE_GL_ERROR(glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(FEParticleInstanceData), reinterpret_cast<void*>(offsetof(FEParticleInstanceData, Rotation))));
	FE_GL_ERROR(glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(FEParticleInstanceData), reinterpret_cast<void*>(offsetof(FEParticleInstanceData, FlipbookFrame))));
	FE_GL_ERROR(glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, sizeof(FEParticleInstanceData), reinterpret_cast<void*>(offsetof(FEParticleInstanceData, Velocity))));
	FE_GL_ERROR(glEnableVertexAttribArray(1));
	FE_GL_ERROR(glEnableVertexAttribArray(2));
	FE_GL_ERROR(glEnableVertexAttribArray(3));
	FE_GL_ERROR(glEnableVertexAttribArray(4));
	FE_GL_ERROR(glEnableVertexAttribArray(5));
	FE_GL_ERROR(glVertexAttribDivisor(1, 1));
	FE_GL_ERROR(glVertexAttribDivisor(2, 1));
	FE_GL_ERROR(glVertexAttribDivisor(3, 1));
	FE_GL_ERROR(glVertexAttribDivisor(4, 1));
	FE_GL_ERROR(glVertexAttribDivisor(5, 1));

	FE_GL_ERROR(glBindVertexArray(0));
	FE_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, 0));
}

static const uint32_t RandomValueOfLifetime = 0;
static const uint32_t RandomValueOfSpeed = 1;
static const uint32_t RandomValueOfAngleFromAxis = 2;
static const uint32_t RandomValueOfAngleAroundAxis = 3;
static const uint32_t RandomValueOfFirstShapeCoordinate = 4;
static const uint32_t RandomValueOfSecondShapeCoordinate = 5;
static const uint32_t RandomValueOfThirdShapeCoordinate = 6;
static const uint32_t RandomValueOfSize = 7;
static const uint32_t RandomValueOfColor = 8;
static const uint32_t RandomValueOfRotation = 9;
static const uint32_t RandomValueOfRotationSpeed = 10;
static const uint32_t RandomValueOfFlipbookFrame = 11;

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
		{
			const float DistanceFromCenter = std::cbrt(glm::mix(std::pow(Emitter.ShapeInnerRadius, 3.0f), std::pow(Emitter.ShapeRadius, 3.0f), FirstRandomNumber));
			return GetDirectionInCone(glm::vec3(0.0f, 1.0f, 0.0f), 180.0f, SecondRandomNumber, ThirdRandomNumber) * DistanceFromCenter;
		}

		case FEParticleEmissionShape::Box:
			return (glm::vec3(FirstRandomNumber, SecondRandomNumber, ThirdRandomNumber) - glm::vec3(0.5f)) * Emitter.ShapeBoxSize;

		case FEParticleEmissionShape::Disc:
		{
			glm::vec3 Tangent, Bitangent;
			GetPerpendicularDirections(GetDirectionOrUp(Emitter.StartDirection), Tangent, Bitangent);
			const float AngleAroundCenter = glm::radians(360.0f * SecondRandomNumber);
			const float DistanceFromCenter = std::sqrt(glm::mix(std::pow(Emitter.ShapeInnerRadius, 2.0f), std::pow(Emitter.ShapeRadius, 2.0f), FirstRandomNumber));
			return (Tangent * std::cos(AngleAroundCenter) + Bitangent * std::sin(AngleAroundCenter)) * DistanceFromCenter;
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

static void MoveParticlesWithEntity(FEParticlePool& Pool, const glm::vec3& OldPosition, const glm::quat& OldRotation, const glm::vec3& NewPosition, const glm::quat& NewRotation)
{
	if (NewPosition == OldPosition && NewRotation == OldRotation)
		return;

	const glm::quat Turn = NewRotation * glm::inverse(OldRotation);
	for (size_t i = 0; i < Pool.AliveCount; i++)
	{
		Pool.Positions[i] = NewPosition + Turn * (Pool.Positions[i] - OldPosition);
		Pool.Velocities[i] = Turn * Pool.Velocities[i];
	}
}

// Entities with the same effect, emitters of one effect and restarts get different particles.
static uint32_t GetFirstSeed(const FEUUID& EntityID, const FEUUID& EmitterID, const uint32_t PlayCount)
{
	const uint32_t EntityHash = static_cast<uint32_t>(std::hash<FEUUID>{}(EntityID));
	const uint32_t EmitterHash = static_cast<uint32_t>(std::hash<FEUUID>{}(EmitterID));
	return FERandom::HashNumber(FERandom::HashNumber(EntityHash + PlayCount) + EmitterHash);
}

void FEParticleSystem::IndividualUpdate(FEEntity* Entity, const float DeltaTime)
{
	FEParticleComponent& ParticleComponent = Entity->GetComponent<FEParticleComponent>();
	FEParticleEffect* ParticleEffect = ParticleComponent.GetParticleEffect();
	if (ParticleEffect == nullptr || ParticleComponent.IsFinished())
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

	FETransformComponent& TransformComponent = Entity->GetComponent<FETransformComponent>();
	const glm::mat4 EmitterWorldMatrix = TransformComponent.GetWorldMatrix();
	const glm::vec3 EntityPosition = glm::vec3(EmitterWorldMatrix[3]);
	const glm::quat EntityRotation = TransformComponent.GetQuaternion(FE_WORLD_SPACE);
	const double PlaybackTimeBeforeUpdate = ParticleComponent.PlaybackTime;
	ParticleComponent.PlaybackTime += DeltaTime;

	for (size_t i = 0; i < ParticleEffect->GetEmitterCount(); i++)
	{
		FEParticleEmitter* Emitter = ParticleEffect->GetEmitter(i);
		if (ParticleComponent.EmitterPools.find(Emitter->ID) == ParticleComponent.EmitterPools.end())
			ParticleComponent.EmitterPools[Emitter->ID].NextSeed = GetFirstSeed(Entity->GetID(), Emitter->ID, ParticleComponent.PlayCount);

		FEParticlePool& Pool = ParticleComponent.EmitterPools[Emitter->ID];
		if (Emitter->bLocalSpace)
			MoveParticlesWithEntity(Pool, ParticleComponent.LastEntityPosition, ParticleComponent.LastEntityRotation, EntityPosition, EntityRotation);

		UpdatePool(Pool, *Emitter, EmitterWorldMatrix, DeltaTime, PlaybackTimeBeforeUpdate, ParticleComponent.bEmitting);

		if (bDebugDrawEnabled)
			DebugDrawPool(Pool);
	}

	ParticleComponent.LastEntityPosition = EntityPosition;
	ParticleComponent.LastEntityRotation = EntityRotation;
}

static void SpawnParticle(FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::mat4& EmitterWorldMatrix)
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
}

// How many times the burst happens from StartTime to EndTime of the emitter, a burst at StartTime counts and a burst at EndTime does not.
static size_t GetCountOfBurstRepeats(const FEParticleBurst& Burst, const FEParticleEmitter& Emitter, const double StartTime, const double EndTime)
{
	if (Burst.Time < 0.0f || Burst.Time >= Emitter.Duration)
		return 0;

	// Burst happens at Burst.Time in each cycle. An emitter that is not looping has no time after its first cycle.
	const double FirstCycle = std::max(std::ceil((StartTime - Burst.Time) / Emitter.Duration), 0.0);
	const double CycleAfterLast = std::ceil((EndTime - Burst.Time) / Emitter.Duration);
	return static_cast<size_t>(std::max(CycleAfterLast - FirstCycle, 0.0));
}

static glm::vec3 GetNoiseAcceleration(const FEParticleEmitter& Emitter, const glm::vec3& PositionInNoise, const uint32_t Seed, const float Age)
{
	if (Emitter.NoiseType == FEParticleNoiseType::Jitter)
		return FENoise::GetVectorNoiseOverTime(Seed, Age * Emitter.NoiseFrequency) * Emitter.NoiseStrength;

	glm::vec3 SumOfOctaves = glm::vec3(0.0f);
	glm::vec3 PositionInOctave = PositionInNoise;
	for (int i = 0; i < Emitter.NoiseOctaves; i++)
	{
		switch (Emitter.NoiseType)
		{
			case FEParticleNoiseType::FlatSwirl:
				SumOfOctaves += FENoise::GetHorizontalCurlNoise(PositionInOctave);
				break;

			case FEParticleNoiseType::Drift:
				SumOfOctaves += FENoise::GetVectorNoise(PositionInOctave);
				break;

			default:
				SumOfOctaves += FENoise::GetCurlNoise(PositionInOctave);
		}

		// Offset is any number that is not whole, with it grids of the octaves do not start at the same point.
		PositionInOctave = PositionInOctave * 2.0f + 17.3f;
	}

	return SumOfOctaves * Emitter.NoiseStrength;
}

void FEParticleSystem::UpdatePool(FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::mat4& EmitterWorldMatrix, const float DeltaTime, const double PlaybackTimeBeforeUpdate, const bool bEmitting)
{
	if (Pool.GetCapacity() != Emitter.MaxParticleCount)
		Pool.SetCapacity(Emitter.MaxParticleCount);

	// Drag slows a particle down during the whole update, so it is moved with its average velocity in the update.
	const float DragInUpdate = Emitter.Drag * DeltaTime;
	const float VelocityMultiplierAtEndOfUpdate = std::exp(-DragInUpdate);
	const float AverageVelocityMultiplier = DragInUpdate != 0.0f ? -std::expm1(-DragInUpdate) / DragInUpdate : 1.0f;

	// Noise of an emitter in local space moves with the entity, so a flame that is carried looks like one that stands still.
	const glm::vec3 NoiseOrigin = Emitter.bLocalSpace ? glm::vec3(EmitterWorldMatrix[3]) : glm::vec3(0.0f);
	const float NoiseScroll = static_cast<float>(PlaybackTimeBeforeUpdate * Emitter.NoiseScrollSpeed);

	size_t i = 0;
	while (i < Pool.AliveCount)
	{
		Pool.Ages[i] += DeltaTime;
		if (Pool.Ages[i] >= Pool.Lifetimes[i])
		{
			Pool.RemoveParticle(i);
			continue;
		}

		glm::vec3 Acceleration = Emitter.Acceleration;
		if (Emitter.NoiseStrength != 0.0f)
			Acceleration += GetNoiseAcceleration(Emitter, (Pool.Positions[i] - NoiseOrigin) * Emitter.NoiseFrequency + NoiseScroll, Pool.Seeds[i], Pool.Ages[i]);

		Pool.Velocities[i] += Acceleration * DeltaTime;
		Pool.Positions[i] += Pool.Velocities[i] * AverageVelocityMultiplier * DeltaTime;
		Pool.Velocities[i] *= VelocityMultiplierAtEndOfUpdate;
		i++;
	}

	// Emitter emits after its start delay, and only for its duration if it is not looping.
	// Only the part of the update that is inside this time counts, so the number of particles does not depend on the frame rate.
	const double EmissionStartTime = std::max(PlaybackTimeBeforeUpdate - Emitter.StartDelay, 0.0);
	double EmissionEndTime = PlaybackTimeBeforeUpdate + DeltaTime - Emitter.StartDelay;
	if (!Emitter.bLooping)
		EmissionEndTime = std::min(EmissionEndTime, static_cast<double>(Emitter.Duration));

	if (!bEmitting || EmissionEndTime <= EmissionStartTime)
		return;

	// Bursts take places in the pool before the rate does.
	for (const FEParticleBurst& Burst : Emitter.Bursts)
	{
		size_t ParticlesToSpawn = GetCountOfBurstRepeats(Burst, Emitter, EmissionStartTime, EmissionEndTime) * Burst.Count;
		while (ParticlesToSpawn > 0 && Pool.AliveCount < Pool.GetCapacity())
		{
			SpawnParticle(Pool, Emitter, EmitterWorldMatrix);
			ParticlesToSpawn--;
		}
	}

	Pool.SpawnAccumulator += Emitter.SpawnRate * static_cast<float>(EmissionEndTime - EmissionStartTime);
	while (Pool.SpawnAccumulator >= 1.0f)
	{
		if (Pool.AliveCount < Pool.GetCapacity())
			SpawnParticle(Pool, Emitter, EmitterWorldMatrix);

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

void FEParticleSystem::Render(FEEntity* Entity, FEEntity* Camera, FETexture* SceneDepthTexture)
{
	FEParticleComponent& ParticleComponent = Entity->GetComponent<FEParticleComponent>();
	FEParticleEffect* ParticleEffect = ParticleComponent.GetParticleEffect();
	if (ParticleEffect == nullptr)
		return;

	const glm::quat EntityRotation = Entity->GetComponent<FETransformComponent>().GetQuaternion(FE_WORLD_SPACE);
	FECameraComponent& CameraComponent = Camera->GetComponent<FECameraComponent>();
	ParticleShader->Start();
	ParticleShader->UpdateUniformData("FEViewMatrix", CameraComponent.GetViewMatrix());
	ParticleShader->UpdateUniformData("FEProjectionMatrix", CameraComponent.GetProjectionMatrix());
	ParticleShader->UpdateUniformData("FEGamma", CameraComponent.GetGamma());
	ParticleShader->UpdateUniformData("FENearPlane", CameraComponent.GetNearPlane());
	ParticleShader->UpdateUniformData("FEFarPlane", CameraComponent.GetFarPlane());
	if (SceneDepthTexture != nullptr)
		SceneDepthTexture->Bind(1);

	FE_GL_ERROR(glBindVertexArray(ParticleVAO));
	// Emitters are drawn in their order in the effect.
	for (size_t i = 0; i < ParticleEffect->GetEmitterCount(); i++)
	{
		const FEParticleEmitter* Emitter = ParticleEffect->GetEmitter(i);
		const auto PoolIterator = ParticleComponent.EmitterPools.find(Emitter->ID);
		if (PoolIterator == ParticleComponent.EmitterPools.end() || PoolIterator->second.AliveCount == 0)
			continue;

		RenderPool(PoolIterator->second, *Emitter, EntityRotation, CameraComponent.GetViewMatrix(), SceneDepthTexture != nullptr);
	}
	FE_GL_ERROR(glBindVertexArray(0));

	if (SceneDepthTexture != nullptr)
		SceneDepthTexture->UnBind();

	ParticleShader->Stop();
}

// Fractional part of the result is how much of the next frame is blended in.
static float GetFlipbookFrame(const FEParticleEmitter& Emitter, const uint32_t Seed, const float Age, const float PartOfLifetime)
{
	const float FrameCount = static_cast<float>(Emitter.GetFlipbookFrameCount());
	const float RandomFrame = FERandom::GetRandomNumberFromSeed(Seed, RandomValueOfFlipbookFrame) * FrameCount;
	float Frame = 0.0f;
	switch (Emitter.FlipbookMode)
	{
		case FEParticleFlipbookMode::RandomFrame:
			return std::floor(RandomFrame);

		// Loop starts at a random frame, so particles do not play it in sync.
		case FEParticleFlipbookMode::Loop:
			Frame = std::fmod(RandomFrame + Age * Emitter.FlipbookFramesPerSecond, FrameCount);
			break;

		default:
			Frame = std::min(PartOfLifetime * FrameCount, FrameCount - 1.0f);
	}

	return Emitter.bBlendFlipbookFrames ? Frame : std::floor(Frame);
}

void FEParticleSystem::RenderPool(const FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::quat& EntityRotation, const glm::mat4& ViewMatrix, const bool bSceneDepthIsAvailable)
{
	// Translucent and PremultipliedAlpha look right only when far particles are drawn first, other modes look the same in any order.
	const bool bFarParticlesAreDrawnFirst = Emitter.BlendMode == FEBlendMode::Translucent || Emitter.BlendMode == FEBlendMode::PremultipliedAlpha;
	if (bFarParticlesAreDrawnFirst)
	{
		// Camera looks along negative Z of view space, so a far particle has a smaller depth.
		const glm::vec3 ViewDepthAxis = glm::vec3(ViewMatrix[0][2], ViewMatrix[1][2], ViewMatrix[2][2]);
		DrawOrderKeys.resize(Pool.AliveCount);
		for (size_t i = 0; i < Pool.AliveCount; i++)
		{
			// Bits of a float are changed so that they are in the order of the numbers.
			uint32_t DepthBits = std::bit_cast<uint32_t>(glm::dot(ViewDepthAxis, Pool.Positions[i]));
			DepthBits ^= (DepthBits >> 31) != 0 ? 0xFFFFFFFF : 0x80000000;
			// Seed does not change while a particle is alive, so particles with the same depth keep their order.
			DrawOrderKeys[i] = { (static_cast<uint64_t>(DepthBits) << 32) | Pool.Seeds[i], static_cast<uint32_t>(i) };
		}

		// 8 passes of 8 bits, with more bits in a pass its tables do not fit in the stack.
		entt::radix_sort<8, 64>{}(DrawOrderKeys.begin(), DrawOrderKeys.end(), [](const FEParticleDrawOrderKey& Key) { return Key.DepthAndSeed; });
	}

	InstanceData.resize(Pool.AliveCount);
	for (size_t i = 0; i < Pool.AliveCount; i++)
	{
		const size_t ParticleIndex = bFarParticlesAreDrawnFirst ? DrawOrderKeys[i].ParticleIndex : i;
		const float PartOfLifetime = Pool.Ages[ParticleIndex] / Pool.Lifetimes[ParticleIndex];
		// Random values come from the seed, so they stay the same for the whole life of a particle.
		const uint32_t Seed = Pool.Seeds[ParticleIndex];
		const float StartSize = FERandom::GetRandomNumberInRange(Seed, RandomValueOfSize, Emitter.MinStartSize, Emitter.MaxStartSize);
		const glm::vec4 StartColor = glm::mix(Emitter.RandomStartColorFrom, Emitter.RandomStartColorTo, FERandom::GetRandomNumberFromSeed(Seed, RandomValueOfColor));
		const float StartRotation = FERandom::GetRandomNumberInRange(Seed, RandomValueOfRotation, Emitter.MinStartRotation, Emitter.MaxStartRotation);
		const float RotationSpeed = FERandom::GetRandomNumberInRange(Seed, RandomValueOfRotationSpeed, Emitter.MinRotationSpeed, Emitter.MaxRotationSpeed);
		const float Size = std::max(0.0f, StartSize * Emitter.SizeOverLifetime.GetValue(PartOfLifetime));
		InstanceData[i].PositionAndSize = glm::vec4(Pool.Positions[ParticleIndex], Size);
		InstanceData[i].Color = StartColor * Emitter.ColorOverLifetime.GetColor(PartOfLifetime);
		InstanceData[i].Rotation = glm::radians(StartRotation + RotationSpeed * Pool.Ages[ParticleIndex]);
		InstanceData[i].FlipbookFrame = GetFlipbookFrame(Emitter, Seed, Pool.Ages[ParticleIndex], PartOfLifetime);
		InstanceData[i].Velocity = Pool.Velocities[ParticleIndex];
	}

	// New storage on every upload, so the driver does not wait for the GPU to finish the previous draw from this buffer.
	FE_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, InstanceBuffer));
	FE_GL_ERROR(glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(Pool.AliveCount * sizeof(FEParticleInstanceData)), InstanceData.data(), GL_STREAM_DRAW));
	FE_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, 0));

	// Quad that faces the camera lies in the plane of the screen.
	glm::vec3 QuadRightInView = glm::vec3(1.0f, 0.0f, 0.0f);
	glm::vec3 QuadUpInView = glm::vec3(0.0f, 1.0f, 0.0f);
	if (!Emitter.bFaceCamera && Emitter.StretchBySpeed == 0.0f)
	{
		GetPerpendicularDirections(GetDirectionOrUp(Emitter.FacingDirection), QuadRightInView, QuadUpInView);
		QuadRightInView = glm::mat3(ViewMatrix) * (EntityRotation * QuadRightInView);
		QuadUpInView = glm::mat3(ViewMatrix) * (EntityRotation * QuadUpInView);
	}

	// Texture that was deleted is not found, particles are drawn without it.
	FETexture* Texture = RESOURCE_MANAGER.GetTexture(Emitter.TextureID);
	ParticleShader->UpdateUniformData("HasTexture", Texture != nullptr ? 1 : 0);
	ParticleShader->UpdateUniformData("FlipbookColumns", Emitter.FlipbookColumns);
	ParticleShader->UpdateUniformData("FlipbookRows", Emitter.FlipbookRows);
	ParticleShader->UpdateUniformData("FlipbookFrameCount", Emitter.GetFlipbookFrameCount());
	ParticleShader->UpdateUniformData("StretchBySpeed", Emitter.StretchBySpeed);
	ParticleShader->UpdateUniformData("QuadRightInView", QuadRightInView);
	ParticleShader->UpdateUniformData("QuadUpInView", QuadUpInView);
	ParticleShader->UpdateUniformData("BlendMode", static_cast<int>(Emitter.BlendMode));
	ParticleShader->UpdateUniformData("FadeDistanceToSceneGeometry", bSceneDepthIsAvailable ? Emitter.FadeDistanceToSceneGeometry : 0.0f);
	ParticleShader->UpdateUniformData("FadeDistanceToCamera", Emitter.FadeDistanceToCamera);
	ParticleShader->LoadUniformsDataToGPU();
	if (Texture != nullptr)
		Texture->Bind(0);

	switch (Emitter.BlendMode)
	{
		case FEBlendMode::Translucent:
			FE_GL_ERROR(glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE));
			break;

		case FEBlendMode::PremultipliedAlpha:
			FE_GL_ERROR(glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE));
			break;

		case FEBlendMode::Multiply:
			FE_GL_ERROR(glBlendFuncSeparate(GL_DST_COLOR, GL_ZERO, GL_ZERO, GL_ONE));
			break;

		// Opaque and Masked are not supported for particles, they are drawn as Additive.
		default:
			FE_GL_ERROR(glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE));
	}

	FE_GL_ERROR(glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(Pool.AliveCount)));

	if (Texture != nullptr)
		Texture->UnBind();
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

	const FEParticleComponent& SourceComponent = SourceEntity->GetComponent<FEParticleComponent>();
	TargetEntity->AddComponent<FEParticleComponent>(SourceComponent.GetParticleEffect());
	FEParticleComponent& TargetComponent = TargetEntity->GetComponent<FEParticleComponent>();
	TargetComponent.SetPlayOnStartEnabled(SourceComponent.IsPlayOnStartEnabled());
	if (!TargetComponent.IsPlayOnStartEnabled())
		TargetComponent.Stop();
}

Json::Value FEParticleSystem::ParticleComponentToJson(FEEntity* Entity)
{
	Json::Value Root;
	if (Entity == nullptr || !Entity->HasComponent<FEParticleComponent>())
	{
		LOG.Add("FEParticleSystem::ParticleComponentToJson Entity is nullptr or does not have FEParticleComponent", "FE_LOG_ECS", FE_LOG_WARNING);
		return Root;
	}

	const FEParticleComponent& ParticleComponent = Entity->GetComponent<FEParticleComponent>();
	Root["PlayOnStart"] = ParticleComponent.IsPlayOnStartEnabled();
	FEParticleEffect* ParticleEffect = ParticleComponent.GetParticleEffect();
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

	FEParticleComponent& ParticleComponent = Entity->GetComponent<FEParticleComponent>();
	if (Root.isMember("PlayOnStart"))
		ParticleComponent.SetPlayOnStartEnabled(Root["PlayOnStart"].asBool());

	// SetParticleEffect() starts the effect or leaves it waiting for Play(), so play on start is set before it.
	FEParticleEffect* ParticleEffect = RESOURCE_MANAGER.GetParticleEffect(UNIQUE_ID.FromString(Root["ParticleEffectID"].asString()));
	ParticleComponent.SetParticleEffect(ParticleEffect);
}