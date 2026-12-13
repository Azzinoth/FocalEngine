#pragma once
#include "../../Scene/FESceneManager.h"

namespace FocalEngine
{
	class FOCAL_ENGINE_API FEParticleSystem
	{
		SINGLETON_PRIVATE_PART(FEParticleSystem)
	public:
		SINGLETON_PUBLIC_PART(FEParticleSystem)
	};

#ifdef FOCAL_ENGINE_SHARED
	extern "C" __declspec(dllexport) void* GetParticleSystem();
	#define PARTICLE_SYSTEM (*static_cast<FEParticleSystem*>(GetParticleSystem()))
#else
	#define PARTICLE_SYSTEM FEParticleSystem::GetInstance()
#endif
}