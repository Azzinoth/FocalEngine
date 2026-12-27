#pragma once
#include "../Core/FEObject.h"
#include "../../Core/FEGradient.h"
#include "../../Renderer/FEBlendMode.h"

namespace FocalEngine
{
	enum class FEParticleEmissionShape
	{
		Point,
		Sphere,
		Box,
		Disc
	};

	enum class FEParticleFlipbookMode
	{
		OverLifetime,
		RandomFrame,
		Loop
	};

	enum class FEParticleNoiseType
	{
		Swirl,
		// Swirls that lie flat, they do not move particles up or down.
		FlatSwirl,
		// Particles gather in streams.
		Drift,
		// Each particle shakes on its own.
		Jitter
	};

	struct FEParticleBurst
	{
		// Seconds from the start of a cycle of the emitter, a burst with a time that is not less than Duration of the emitter never happens.
		float Time = 0.0f;
		size_t Count = 10;
	};

	struct FEParticleEmitter
	{
		FEUUID ID;
		std::string Name = "Unnamed Emitter";

		size_t MaxParticleCount = 1000;
		float SpawnRate = 20.0f;
		// Emitter starts to emit this many seconds after the start of the effect.
		float StartDelay = 0.0f;
		// Emitter that is not looping stops to emit after Duration seconds, its particles live on.
		float Duration = 5.0f;
		bool bLooping = true;
		// Particles that are alive move and turn together with the entity, otherwise they stay where they were emitted.
		bool bLocalSpace = false;
		// Bursts emit their particles at once, a looping emitter repeats them in each cycle of its duration.
		std::vector<FEParticleBurst> Bursts;
		FEParticleEmissionShape EmissionShape = FEParticleEmissionShape::Point;
		float ShapeRadius = 0.5f;
		// Sphere and disc are empty closer to their center than this distance.
		float ShapeInnerRadius = 0.0f;
		glm::vec3 ShapeBoxSize = glm::vec3(1.0f);
		bool bVelocityAwayFromShapeCenter = false;
		float MinParticleLifetime = 0.8f;
		float MaxParticleLifetime = 1.2f;
		glm::vec3 StartDirection = glm::vec3(0.0f, 1.0f, 0.0f);
		float SpreadAngle = 20.0f;
		float MinStartSpeed = 4.0f;
		float MaxStartSpeed = 6.0f;
		float MinStartSize = 0.2f;
		float MaxStartSize = 0.2f;
		float MinStartRotation = 0.0f;
		float MaxStartRotation = 0.0f;
		float MinRotationSpeed = 0.0f;
		float MaxRotationSpeed = 0.0f;
		glm::vec4 RandomStartColorFrom = glm::vec4(1.0f, 0.61f, 0.72f, 1.0f);
		glm::vec4 RandomStartColorTo = glm::vec4(1.0f, 0.61f, 0.72f, 1.0f);
		glm::vec3 Acceleration = glm::vec3(0.0f, -9.81f, 0.0f);
		float Drag = 0.0f;
		// Average acceleration by one octave of noise, 0 turns the noise off.
		float NoiseStrength = 0.0f;
		FEParticleNoiseType NoiseType = FEParticleNoiseType::Swirl;
		// Each next octave has the same strength and swirls of half the size, Jitter does not use it.
		int NoiseOctaves = 1;
		// Swirls of noise per meter, for Jitter it is changes of direction per second.
		float NoiseFrequency = 1.0f;
		// With 0 noise does not change with time, Jitter does not use it.
		float NoiseScrollSpeed = 0.5f;
		FEGradient ColorOverLifetime;
		FECurve SizeOverLifetime = FECurve(1.0f);
		FEUUID TextureID;
		// Texture is a grid of frames, they go row by row from the left top corner.
		int FlipbookColumns = 1;
		int FlipbookRows = 1;
		// Cells at the end of the grid that have no frame.
		int FlipbookEmptyCellCount = 0;
		FEParticleFlipbookMode FlipbookMode = FEParticleFlipbookMode::OverLifetime;
		float FlipbookFramesPerSecond = 30.0f;
		bool bBlendFlipbookFrames = false;
		FEBlendMode BlendMode = FEBlendMode::Additive;
		// Particles fade out over this distance in front of scene geometry, 0 turns the fade off.
		float FadeDistanceToSceneGeometry = 0.0f;
		// Particles that are closer to the camera than this distance fade out, 0 turns the fade off.
		float FadeDistanceToCamera = 0.0f;
		float StretchBySpeed = 0.0f;
		bool bFaceCamera = true;
		// Direction in which pictures rotated if they do not face the camera, relative to the entity.
		glm::vec3 FacingDirection = glm::vec3(0.0f, 0.0f, 1.0f);

		int GetFlipbookFrameCount() const;
	};

	class FEParticleEffect : public FEObject
	{
		friend class FEResourceManager;

		std::vector<FEParticleEmitter> Emitters;

		FEParticleEffect(const std::string& Name);
		~FEParticleEffect();
	public:
		size_t GetEmitterCount() const;
		FEParticleEmitter* GetEmitter(size_t EmitterIndex);
		FEParticleEmitter* GetEmitterByID(const FEUUID& EmitterID);
		void AddEmitter(const FEParticleEmitter& NewEmitter = FEParticleEmitter());
		void RemoveEmitter(size_t EmitterIndex);
	};
}