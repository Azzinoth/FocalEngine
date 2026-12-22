#include "FEParticleEffect.h"
using namespace FocalEngine;

int FEParticleEmitter::GetFlipbookFrameCount() const
{
	return std::max(1, FlipbookColumns * FlipbookRows - FlipbookEmptyCellCount);
}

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

FEParticleEmitter* FEParticleEffect::GetEmitterByID(const FEUUID& EmitterID)
{
	for (size_t i = 0; i < Emitters.size(); i++)
	{
		if (Emitters[i].ID == EmitterID)
			return &Emitters[i];
	}

	return nullptr;
}

void FEParticleEffect::AddEmitter(const FEParticleEmitter& NewEmitter)
{
	Emitters.push_back(NewEmitter);
	FEParticleEmitter& AddedEmitter = Emitters.back();
	if (UNIQUE_ID.IsNull(AddedEmitter.ID) || GetEmitterByID(AddedEmitter.ID) != &AddedEmitter)
		AddedEmitter.ID = UNIQUE_ID.GenerateID();
}

void FEParticleEffect::RemoveEmitter(const size_t EmitterIndex)
{
	if (EmitterIndex >= Emitters.size())
		return;

	Emitters.erase(Emitters.begin() + EmitterIndex);
}