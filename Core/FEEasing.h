#pragma once
#include "FECoreIncludes.h"

namespace FocalEngine
{
	enum class FEEasingFunction
	{
		Constant,
		Linear,
		SineIn,
		SineOut,
		SineInOut,
		QuadraticIn,
		QuadraticOut,
		QuadraticInOut,
		CubicIn,
		CubicOut,
		CubicInOut,
		QuarticIn,
		QuarticOut,
		QuarticInOut,
		QuinticIn,
		QuinticOut,
		QuinticInOut,
		ExponentialIn,
		ExponentialOut,
		ExponentialInOut,
		CircularIn,
		CircularOut,
		CircularInOut,
		BackIn,
		BackOut,
		BackInOut,
		ElasticIn,
		ElasticOut,
		ElasticInOut,
		BounceIn,
		BounceOut,
		BounceInOut
	};

	class FOCAL_ENGINE_API FEEasing
	{
	public:
		FEEasing() = delete;

		// Factor is clamped to [0, 1]. Back and Elastic functions go outside of [0, 1] on the way.
		static float GetEasedFactor(FEEasingFunction Function, float Factor);

		static size_t GetFunctionCount();
		static std::string GetFunctionName(FEEasingFunction Function);
	};
}