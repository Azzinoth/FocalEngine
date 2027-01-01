#include "FESkyDomeComponent.h"
using namespace FocalEngine;

FESkyDomeComponent::FESkyDomeComponent()
{
	
}

FESkyType FESkyDomeComponent::GetSkyType() const
{
	return SkyType;
}

void FESkyDomeComponent::SetSkyType(const FESkyType NewValue)
{
	SkyType = NewValue;
}

FETexture* FESkyDomeComponent::GetCubeTexture() const
{
	return CubeTexture;
}

void FESkyDomeComponent::SetCubeTexture(FETexture* NewValue)
{
	CubeTexture = NewValue;
}

float FESkyDomeComponent::GetRotation() const
{
	return Rotation;
}

void FESkyDomeComponent::SetRotation(const float NewValue)
{
	Rotation = NewValue;
}

float FESkyDomeComponent::GetBrightness() const
{
	return Brightness;
}

void FESkyDomeComponent::SetBrightness(const float NewValue)
{
	Brightness = std::max(NewValue, 0.0f);
}

glm::vec3 FESkyDomeComponent::GetTint() const
{
	return Tint;
}

void FESkyDomeComponent::SetTint(const glm::vec3 NewValue)
{
	Tint = glm::max(NewValue, glm::vec3(0.0f));
}