#pragma once
#include "FECurve.h"

namespace FocalEngine
{
	struct FEGradientColorKey : FEInterpolationKey
	{
		glm::vec3 Color = glm::vec3(1.0f);
	};

	class FOCAL_ENGINE_API FEGradient
	{
		std::vector<FEGradientColorKey> ColorKeys;
		FECurve AlphaCurve = FECurve(1.0f);
	public:
		FEGradient();

		glm::vec4 GetColor(float Time) const;

		size_t GetColorKeyCount() const;
		FEGradientColorKey GetColorKey(size_t KeyIndex) const;
		// Keys are kept sorted by time, returns index of the key after sorting.
		size_t AddColorKey(const FEGradientColorKey& NewKey);
		size_t SetColorKey(size_t KeyIndex, const FEGradientColorKey& NewKey);
		void RemoveColorKey(size_t KeyIndex);

		FECurve& GetAlphaCurve();
		const FECurve& GetAlphaCurve() const;

		std::vector<glm::vec4> GetEvenlySpacedColors(size_t SampleCount, float FirstTime = 0.0f, float LastTime = 1.0f) const;

		Json::Value ToJson() const;
		void FromJson(const Json::Value& Root);
	};
}