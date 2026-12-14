#pragma once
#include "../Core/FEObject.h"

namespace FocalEngine
{
	struct FEParticleEmitter
	{
		FEUUID ID;
		std::string Name = "Unnamed Emitter";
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