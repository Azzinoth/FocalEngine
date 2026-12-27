#pragma once
#include "../../Scene/FESceneManager.h"

namespace FocalEngine
{
	struct FEParticleInstanceData
	{
		glm::vec4 PositionAndSize;
		glm::vec4 Color;
		float Rotation;
		float FlipbookFrame;
		glm::vec3 Velocity;
	};

	class FOCAL_ENGINE_API FEParticleSystem
	{
		friend class FEngine;
		friend class FERenderer;

		SINGLETON_PRIVATE_PART(FEParticleSystem)

		void Update(double DeltaTime);
		void IndividualUpdate(FEEntity* Entity, float DeltaTime);
		void UpdatePool(FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::mat4& EmitterWorldMatrix, float DeltaTime, double PlaybackTimeBeforeUpdate, bool bEmitting);

		FEShader* ParticleShader = nullptr;
		GLuint ParticleVAO = 0;
		GLuint QuadCornerBuffer = 0;
		GLuint InstanceBuffer = 0;
		std::vector<FEParticleInstanceData> InstanceData;

		struct FEParticleDrawOrderKey
		{
			// Depth in view space is in the high half, seed of the particle is in the low half.
			uint64_t DepthAndSeed;
			uint32_t ParticleIndex;
		};
		std::vector<FEParticleDrawOrderKey> DrawOrderKeys;

		void InitializeRenderingBuffers();
		// Without SceneDepthTexture particles do not fade in front of scene geometry.
		void Render(FEEntity* Entity, FEEntity* Camera, FETexture* SceneDepthTexture);
		void RenderPool(const FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::quat& EntityRotation, const glm::mat4& ViewMatrix, bool bSceneDepthIsAvailable);

		bool bDebugDrawEnabled = false;
		void DebugDrawPool(const FEParticlePool& Pool);

		static void DuplicateParticleComponent(FEEntity* SourceEntity, FEEntity* TargetEntity);

		static Json::Value ParticleComponentToJson(FEEntity* Entity);
		static void ParticleComponentFromJson(FEEntity* Entity, const Json::Value& Root);
	public:
		SINGLETON_PUBLIC_PART(FEParticleSystem)

		bool IsDebugDrawEnabled() const;
		void SetDebugDrawEnabled(bool NewValue);
	};

#ifdef FOCAL_ENGINE_SHARED
	extern "C" __declspec(dllexport) void* GetParticleSystem();
	#define PARTICLE_SYSTEM (*static_cast<FEParticleSystem*>(GetParticleSystem()))
#else
	#define PARTICLE_SYSTEM FEParticleSystem::GetInstance()
#endif
}