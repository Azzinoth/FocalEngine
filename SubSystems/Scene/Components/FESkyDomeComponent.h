#pragma once
#include "../Renderer/FEGameModel.h"

namespace FocalEngine
{
	enum class FESkyType
	{
		Atmosphere = 0,
		CubeTexture = 1
	};

	struct FESkyDomeComponent
	{
		FESkyDomeComponent();
		FESkyDomeComponent(FESkyDomeComponent& Other) = default;

		FESkyType GetSkyType() const;
		void SetSkyType(FESkyType NewValue);

		// Without a cube texture, sky with the CubeTexture type is drawn as atmosphere.
		FETexture* GetCubeTexture() const;
		void SetCubeTexture(FETexture* NewValue);

		// Degrees around the up axis, only for the cube texture.
		float GetRotation() const;
		void SetRotation(float NewValue);

		float GetBrightness() const;
		void SetBrightness(float NewValue);

		glm::vec3 GetTint() const;
		void SetTint(glm::vec3 NewValue);
	private:
		FESkyType SkyType = FESkyType::Atmosphere;
		FETexture* CubeTexture = nullptr;
		float Rotation = 0.0f;
		float Brightness = 1.0f;
		glm::vec3 Tint = glm::vec3(1.0f);
	};
}