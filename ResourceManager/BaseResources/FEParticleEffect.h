#pragma once
#include "../Core/FEObject.h"

namespace FocalEngine
{
	class FEParticleEffect : public FEObject
	{
		friend class FEResourceManager;

		FEParticleEffect(const std::string& Name);
		~FEParticleEffect();
	};
}