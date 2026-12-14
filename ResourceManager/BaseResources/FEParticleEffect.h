#pragma once
#include "../Core/FEObject.h"

namespace FocalEngine
{
	struct FEParticleEmitter
	{
		FEUUID ID;
		std::string Name = "Unnamed Emitter";

		size_t MaxParticleCount = 1000;
		float SpawnRate = 20.0f;
		float ParticleLifetime = 1.0f;
		glm::vec3 StartVelocity = glm::vec3(0.0f, 5.0f, 0.0f);
		glm::vec3 Acceleration = glm::vec3(0.0f, -9.81f, 0.0f);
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