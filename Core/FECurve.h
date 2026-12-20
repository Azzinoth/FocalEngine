#pragma once
#include "FEEasing.h"

namespace FocalEngine
{
	struct FEInterpolationKey
	{
		float Time = 0.0f;
		FEEasingFunction InterpolationToNextKey = FEEasingFunction::Linear;
	};

	struct FECurveKey : FEInterpolationKey
	{
		float Value = 0.0f;
	};

	class FOCAL_ENGINE_API FECurve
	{
		std::vector<FECurveKey> Keys;
	public:
		FECurve() = default;
		FECurve(float ConstantValue);

		float GetValue(float Time) const;

		size_t GetKeyCount() const;
		FECurveKey GetKey(size_t KeyIndex) const;
		// Keys are kept sorted by time, returns index of the key after sorting.
		size_t AddKey(const FECurveKey& NewKey);
		size_t SetKey(size_t KeyIndex, const FECurveKey& NewKey);
		void RemoveKey(size_t KeyIndex);

		std::vector<float> GetEvenlySpacedValues(size_t SampleCount, float FirstTime = 0.0f, float LastTime = 1.0f) const;

		Json::Value ToJson() const;
		void FromJson(const Json::Value& Root);
	};
}