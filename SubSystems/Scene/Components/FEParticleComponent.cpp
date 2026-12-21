#include "FEParticleComponent.h"
using namespace FocalEngine;

void FEParticlePool::SetCapacity(const size_t NewCapacity)
{
	Positions.resize(NewCapacity);
	Velocities.resize(NewCapacity);
	Ages.resize(NewCapacity);
	Lifetimes.resize(NewCapacity);
	Seeds.resize(NewCapacity);

	if (AliveCount > NewCapacity)
		AliveCount = NewCapacity;
}

size_t FEParticlePool::GetCapacity() const
{
	return Positions.size();
}

bool FEParticlePool::AddParticle(const glm::vec3& Position, const glm::vec3& Velocity, const float Lifetime, const uint32_t Seed)
{
	if (AliveCount >= GetCapacity())
		return false;

	Positions[AliveCount] = Position;
	Velocities[AliveCount] = Velocity;
	Ages[AliveCount] = 0.0f;
	Lifetimes[AliveCount] = Lifetime;
	Seeds[AliveCount] = Seed;
	AliveCount++;

	return true;
}

void FEParticlePool::RemoveParticle(const size_t Index)
{
	if (Index >= AliveCount)
		return;

	const size_t LastIndex = AliveCount - 1;
	Positions[Index] = Positions[LastIndex];
	Velocities[Index] = Velocities[LastIndex];
	Ages[Index] = Ages[LastIndex];
	Lifetimes[Index] = Lifetimes[LastIndex];
	Seeds[Index] = Seeds[LastIndex];
	AliveCount--;
}

void FEParticlePool::Clear()
{
	AliveCount = 0;
	SpawnAccumulator = 0.0f;
	NextSeed = 0;
}

FEParticleComponent::FEParticleComponent(FEParticleEffect* ParticleEffectToSet)
{
	ParticleEffect = ParticleEffectToSet;
}

FEParticleEffect* FEParticleComponent::GetParticleEffect() const
{
	return ParticleEffect;
}

void FEParticleComponent::SetParticleEffect(FEParticleEffect* NewParticleEffect)
{
	if (ParticleEffect == NewParticleEffect)
		return;

	ParticleEffect = NewParticleEffect;
	Stop();
	if (bPlayOnStart)
		Play();
}

void FEParticleComponent::Play()
{
	if (IsEmitting())
		return;

	for (auto& [EmitterID, Pool] : EmitterPools)
		Pool.SpawnAccumulator = 0.0f;

	PlaybackTime = 0.0;
	bEmitting = true;
}

void FEParticleComponent::StopEmitting()
{
	bEmitting = false;
}

void FEParticleComponent::Stop()
{
	EmitterPools.clear();
	PlaybackTime = 0.0;
	bEmitting = false;
}

void FEParticleComponent::Restart()
{
	Stop();
	Play();
}

bool FEParticleComponent::IsEmitting() const
{
	if (!bEmitting || ParticleEffect == nullptr)
		return false;

	for (size_t i = 0; i < ParticleEffect->GetEmitterCount(); i++)
	{
		const FEParticleEmitter* Emitter = ParticleEffect->GetEmitter(i);
		if (Emitter->bLooping || PlaybackTime - Emitter->StartDelay < Emitter->Duration)
			return true;
	}

	return false;
}

bool FEParticleComponent::IsFinished() const
{
	return !IsEmitting() && GetAliveParticleCount() == 0;
}

bool FEParticleComponent::IsPlayOnStartEnabled() const
{
	return bPlayOnStart;
}

void FEParticleComponent::SetPlayOnStartEnabled(const bool NewValue)
{
	bPlayOnStart = NewValue;
}

double FEParticleComponent::GetPlaybackTime() const
{
	return PlaybackTime;
}

float FEParticleComponent::GetPlaybackSpeed() const
{
	return PlaybackSpeed;
}

void FEParticleComponent::SetPlaybackSpeed(const float NewValue)
{
	PlaybackSpeed = std::max(NewValue, 0.0f);
}

size_t FEParticleComponent::GetAliveParticleCount(const FEUUID& EmitterID) const
{
	const auto PoolIterator = EmitterPools.find(EmitterID);
	return PoolIterator == EmitterPools.end() ? 0 : PoolIterator->second.AliveCount;
}

size_t FEParticleComponent::GetAliveParticleCount() const
{
	size_t Result = 0;
	for (const auto& [EmitterID, Pool] : EmitterPools)
		Result += Pool.AliveCount;

	return Result;
}