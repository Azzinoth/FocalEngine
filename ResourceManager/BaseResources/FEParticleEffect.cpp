#include "FEParticleEffect.h"
using namespace FocalEngine;

FEParticleEffect::FEParticleEffect(const std::string& Name) : FEObject(FE_PARTICLE_EFFECT, Name) {}

FEParticleEffect::~FEParticleEffect() {}

size_t FEParticleEffect::GetEmitterCount() const
{
	return Emitters.size();
}

FEParticleEmitter* FEParticleEffect::GetEmitter(const size_t EmitterIndex)
{
	if (EmitterIndex >= Emitters.size())
		return nullptr;

	return &Emitters[EmitterIndex];
}

void FEParticleEffect::AddEmitter(const FEParticleEmitter& NewEmitter)
{
	Emitters.push_back(NewEmitter);
}

void FEParticleEffect::RemoveEmitter(const size_t EmitterIndex)
{
	if (EmitterIndex >= Emitters.size())
		return;

	Emitters.erase(Emitters.begin() + EmitterIndex);
}