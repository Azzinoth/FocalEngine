#pragma once
#include "../ResourceManager/BaseResources/FETexture.h"

namespace FocalEngine
{
	struct FEReflectionProbeComponent
	{
		friend class FERenderer;
		friend class FEReflectionProbeSystem;

		float GetIntensity() const;
		void SetIntensity(float NewValue);
	private:
		float Intensity = 1.0f;
		FETexture* CubeTexture = nullptr;
	};
}