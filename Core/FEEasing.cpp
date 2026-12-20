#include "FEEasing.h"
#include "glm/gtx/easing.hpp"
using namespace FocalEngine;

struct FEEasingFunctionInfo
{
	const char* Name;
	float (*GetEasedFactor)(const float&);
};

static const FEEasingFunctionInfo EasingFunctions[] =
{
	{ "Constant", [](const float&) { return 0.0f; } },
	{ "Linear", glm::linearInterpolation<float> },
	{ "Sine in", glm::sineEaseIn<float> },
	{ "Sine out", glm::sineEaseOut<float> },
	{ "Sine in-out", glm::sineEaseInOut<float> },
	{ "Quadratic in", glm::quadraticEaseIn<float> },
	{ "Quadratic out", glm::quadraticEaseOut<float> },
	{ "Quadratic in-out", glm::quadraticEaseInOut<float> },
	{ "Cubic in", glm::cubicEaseIn<float> },
	{ "Cubic out", glm::cubicEaseOut<float> },
	{ "Cubic in-out", glm::cubicEaseInOut<float> },
	{ "Quartic in", glm::quarticEaseIn<float> },
	{ "Quartic out", glm::quarticEaseOut<float> },
	{ "Quartic in-out", glm::quarticEaseInOut<float> },
	{ "Quintic in", glm::quinticEaseIn<float> },
	{ "Quintic out", glm::quinticEaseOut<float> },
	{ "Quintic in-out", glm::quinticEaseInOut<float> },
	{ "Exponential in", glm::exponentialEaseIn<float> },
	{ "Exponential out", glm::exponentialEaseOut<float> },
	// glm::exponentialEaseInOut is a little off 0 and 1 at the ends.
	{ "Exponential in-out", [](const float& Factor) { return Factor == 0.0f || Factor == 1.0f ? Factor : glm::exponentialEaseInOut(Factor); } },
	{ "Circular in", glm::circularEaseIn<float> },
	{ "Circular out", glm::circularEaseOut<float> },
	{ "Circular in-out", glm::circularEaseInOut<float> },
	{ "Back in", glm::backEaseIn<float> },
	{ "Back out", glm::backEaseOut<float> },
	{ "Back in-out", glm::backEaseInOut<float> },
	{ "Elastic in", glm::elasticEaseIn<float> },
	{ "Elastic out", glm::elasticEaseOut<float> },
	{ "Elastic in-out", glm::elasticEaseInOut<float> },
	{ "Bounce in", glm::bounceEaseIn<float> },
	{ "Bounce out", glm::bounceEaseOut<float> },
	// First half of glm::bounceEaseInOut is wrong in glm 0.9.9.6.
	{ "Bounce in-out", [](const float& Factor) { return Factor < 0.5f ? 0.5f * glm::bounceEaseIn(Factor * 2.0f) : 0.5f + 0.5f * glm::bounceEaseOut(Factor * 2.0f - 1.0f); } }
};

float FEEasing::GetEasedFactor(const FEEasingFunction Function, const float Factor)
{
	const size_t FunctionIndex = static_cast<size_t>(Function);
	if (FunctionIndex >= GetFunctionCount())
		return Factor;

	return EasingFunctions[FunctionIndex].GetEasedFactor(std::clamp(Factor, 0.0f, 1.0f));
}

size_t FEEasing::GetFunctionCount()
{
	return std::size(EasingFunctions);
}

std::string FEEasing::GetFunctionName(const FEEasingFunction Function)
{
	const size_t FunctionIndex = static_cast<size_t>(Function);
	if (FunctionIndex >= GetFunctionCount())
		return "";

	return EasingFunctions[FunctionIndex].Name;
}