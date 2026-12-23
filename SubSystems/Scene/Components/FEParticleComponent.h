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

		// Starts emission from the beginning if the effect is not emitting, particles that are still alive stay.
		void Play();
		// Emitters stop to emit, particles that are alive live out their lives.
		void StopEmitting();
		// Removes all particles and stops emission.
		void Stop();
		// Stop() and Play().
		void Restart();

		// True while at least one emitter emits or waits for its start delay.
		bool IsEmitting() const;
		// True when nothing is emitted and no particles are alive, also before the first Play().
		bool IsFinished() const;

		// With it the effect plays when its component is created or loaded, without it the effect waits for Play().
		bool IsPlayOnStartEnabled() const;
		void SetPlayOnStartEnabled(bool NewValue);

		// Seconds from the start of emission, it does not grow while the effect is finished.
		double GetPlaybackTime() const;

		float GetPlaybackSpeed() const;
		void SetPlaybackSpeed(float NewValue);

		size_t GetAliveParticleCount(const FEUUID& EmitterID) const;
		size_t GetAliveParticleCount() const;
	private:
		FEParticleEffect* ParticleEffect = nullptr;

		std::unordered_map<FEUUID, FEParticlePool> EmitterPools;
		glm::vec3 LastEntityPosition = glm::vec3(0.0f);
		glm::quat LastEntityRotation = glm::quat(1.0f, glm::vec3(0.0f));
		double PlaybackTime = 0.0;
		uint32_t PlayCount = 0;
		float PlaybackSpeed = 1.0f;
		bool bEmitting = true;
		bool bPlayOnStart = true;
	};
}