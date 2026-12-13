#include "FEParticleComponent.h"
using namespace FocalEngine;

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
	ParticleEffect = NewParticleEffect;
}