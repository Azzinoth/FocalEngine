#include "FEReflectionProbeComponent.h"
using namespace FocalEngine;

float FEReflectionProbeComponent::GetIntensity() const
{
	return Intensity;
}

void FEReflectionProbeComponent::SetIntensity(const float NewValue)
{
	Intensity = std::max(NewValue, 0.0f);
}