#pragma once
#include "../ResourceManager/BaseResources/FEParticleEffect.h"

namespace FocalEngine
{
	struct FEParticlePool
	{
		std::vector<glm::vec3> Positions;
		std::vector<glm::vec3> Velocities;
		std::vector<float> Ages;
		std::vector<float> Lifetimes;
		std::vector<uint32_t> Seeds;

		size_t AliveCount = 0;
		float SpawnAccumulator = 0.0f;
		uint32_t NextSeed = 0;

		void SetCapacity(size_t NewCapacity);
		size_t GetCapacity() const;

		bool AddParticle(const glm::vec3& Position, const glm::vec3& Velocity, float Lifetime, uint32_t Seed);
		void RemoveParticle(size_t Index);
		void Clear();
	};

	struct FEParticleComponent
	{
		friend class FEParticleSystem;

		FEParticleComponent() {};
		FEParticleComponent(FEParticleEffect* ParticleEffectToSet);

		FEParticleEffect* GetParticleEffect() const;
		void SetParticleEffect(FEParticleEffect* NewParticleEffect);

		void Restart();
		double GetPlaybackTime() const;

		float GetPlaybackSpeed() const;
		void SetPlaybackSpeed(float NewValue);

		size_t GetAliveParticleCount(const FEUUID& EmitterID) const;
	private:
		FEParticleEffect* ParticleEffect = nullptr;

		std::unordered_map<FEUUID, FEParticlePool> EmitterPools;
		double PlaybackTime = 0.0;
		float PlaybackSpeed = 1.0f;
	};
}