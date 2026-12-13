#include "FEParticleSystem.h"
using namespace FocalEngine;

#ifdef FOCAL_ENGINE_SHARED
extern "C" __declspec(dllexport) void* GetParticleSystem()
{
	return FEParticleSystem::GetInstancePointer();
}
#endif

FEParticleSystem::FEParticleSystem() {}

FEParticleSystem::~FEParticleSystem() {}