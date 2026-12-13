#pragma once
#include "../ResourceManager/BaseResources/FEParticleEffect.h"

namespace FocalEngine
{
	struct FEParticleComponent
	{
		FEParticleComponent() {};
		FEParticleComponent(FEParticleEffect* ParticleEffectToSet);

		FEParticleEffect* GetParticleEffect() const;
		void SetParticleEffect(FEParticleEffect* NewParticleEffect);
	private:
		FEParticleEffect* ParticleEffect = nullptr;
	};
}