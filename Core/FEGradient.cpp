#include "FEGradient.h"
using namespace FocalEngine;

FEGradient::FEGradient()
{
	ColorKeys.push_back(FEGradientColorKey());
}

glm::vec4 FEGradient::GetColor(const float Time) const
{
	// Back and Elastic functions go outside of the values of keys, alpha stays in [0, 1] and a color is not negative.
	const float Alpha = std::clamp(AlphaCurve.GetValue(Time), 0.0f, 1.0f);
	if (ColorKeys.empty())
		return glm::vec4(0.0f, 0.0f, 0.0f, Alpha);

	if (Time <= ColorKeys.front().Time)
		return glm::vec4(ColorKeys.front().Color, Alpha);

	for (size_t i = 1; i < ColorKeys.size(); i++)
	{
		if (Time < ColorKeys[i].Time)
		{
			const FEGradientColorKey& PreviousKey = ColorKeys[i - 1];
			const float Factor = (Time - PreviousKey.Time) / (ColorKeys[i].Time - PreviousKey.Time);
			const glm::vec3 Color = glm::mix(PreviousKey.Color, ColorKeys[i].Color, FEEasing::GetEasedFactor(PreviousKey.InterpolationToNextKey, Factor));
			return glm::vec4(glm::max(Color, glm::vec3(0.0f)), Alpha);
		}
	}

	return glm::vec4(ColorKeys.back().Color, Alpha);
}

size_t FEGradient::GetColorKeyCount() const
{
	return ColorKeys.size();
}

FEGradientColorKey FEGradient::GetColorKey(const size_t KeyIndex) const
{
	if (KeyIndex >= ColorKeys.size())
		return FEGradientColorKey();

	return ColorKeys[KeyIndex];
}

size_t FEGradient::AddColorKey(const FEGradientColorKey& NewKey)
{
	// Key goes after keys with the same time, so keys added at one time stay in the order they were added.
	size_t NewKeyIndex = 0;
	while (NewKeyIndex < ColorKeys.size() && ColorKeys[NewKeyIndex].Time <= NewKey.Time)
		NewKeyIndex++;

	ColorKeys.insert(ColorKeys.begin() + NewKeyIndex, NewKey);
	return NewKeyIndex;
}

size_t FEGradient::SetColorKey(const size_t KeyIndex, const FEGradientColorKey& NewKey)
{
	if (KeyIndex >= ColorKeys.size())
		return KeyIndex;

	ColorKeys.erase(ColorKeys.begin() + KeyIndex);
	return AddColorKey(NewKey);
}

void FEGradient::RemoveColorKey(const size_t KeyIndex)
{
	if (KeyIndex >= ColorKeys.size())
		return;

	ColorKeys.erase(ColorKeys.begin() + KeyIndex);
}

FECurve& FEGradient::GetAlphaCurve()
{
	return AlphaCurve;
}

const FECurve& FEGradient::GetAlphaCurve() const
{
	return AlphaCurve;
}

std::vector<glm::vec4> FEGradient::GetEvenlySpacedColors(const size_t SampleCount, const float FirstTime, const float LastTime) const
{
	std::vector<glm::vec4> Result(SampleCount);
	for (size_t i = 0; i < SampleCount; i++)
	{
		const float Factor = SampleCount > 1 ? static_cast<float>(i) / static_cast<float>(SampleCount - 1) : 0.0f;
		Result[i] = GetColor(glm::mix(FirstTime, LastTime, Factor));
	}

	return Result;
}

Json::Value FEGradient::ToJson() const
{
	Json::Value Root;
	Json::Value ColorKeysData(Json::arrayValue);
	for (size_t i = 0; i < ColorKeys.size(); i++)
	{
		Json::Value KeyData;
		KeyData["Time"] = ColorKeys[i].Time;
		KeyData["Color"]["R"] = ColorKeys[i].Color.x;
		KeyData["Color"]["G"] = ColorKeys[i].Color.y;
		KeyData["Color"]["B"] = ColorKeys[i].Color.z;
		KeyData["Interpolation"] = static_cast<int>(ColorKeys[i].InterpolationToNextKey);
		ColorKeysData.append(KeyData);
	}
	Root["ColorKeys"] = ColorKeysData;
	Root["AlphaCurve"] = AlphaCurve.ToJson();

	return Root;
}

void FEGradient::FromJson(const Json::Value& Root)
{
	if (!Root.isObject())
		return;

	if (Root["ColorKeys"].isArray())
	{
		ColorKeys.clear();
		const Json::Value& ColorKeysData = Root["ColorKeys"];
		for (Json::ArrayIndex i = 0; i < ColorKeysData.size(); i++)
		{
			FEGradientColorKey Key;
			Key.Time = ColorKeysData[i]["Time"].asFloat();
			Key.Color = glm::vec3(ColorKeysData[i]["Color"]["R"].asFloat(), ColorKeysData[i]["Color"]["G"].asFloat(), ColorKeysData[i]["Color"]["B"].asFloat());
			if (ColorKeysData[i].isMember("Interpolation"))
				Key.InterpolationToNextKey = static_cast<FEEasingFunction>(ColorKeysData[i]["Interpolation"].asInt());

			AddColorKey(Key);
		}
	}

	AlphaCurve.FromJson(Root["AlphaCurve"]);
}