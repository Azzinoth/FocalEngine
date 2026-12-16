#pragma once
#include "../../Scene/FESceneManager.h"

namespace FocalEngine
{
	class FOCAL_ENGINE_API FEParticleSystem
	{
		friend class FEngine;

		SINGLETON_PRIVATE_PART(FEParticleSystem)

		void Update(double DeltaTime);
		void IndividualUpdate(FEEntity* Entity, float DeltaTime);
		void UpdatePool(FEParticlePool& Pool, const FEParticleEmitter& Emitter, const glm::mat4& EmitterWorldMatrix, float DeltaTime);

		FEShader* ParticleShader = nullptr;

		bool bDebugDrawEnabled = true;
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