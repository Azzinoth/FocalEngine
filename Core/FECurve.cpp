#include "FECurve.h"
using namespace FocalEngine;

FECurve::FECurve(const float ConstantValue)
{
	FECurveKey Key;
	Key.Value = ConstantValue;
	Keys.push_back(Key);
}

float FECurve::GetValue(const float Time) const
{
	if (Keys.empty())
		return 0.0f;

	if (Time <= Keys.front().Time)
		return Keys.front().Value;

	for (size_t i = 1; i < Keys.size(); i++)
	{
		if (Time < Keys[i].Time)
		{
			const FECurveKey& PreviousKey = Keys[i - 1];
			const float Factor = (Time - PreviousKey.Time) / (Keys[i].Time - PreviousKey.Time);
			return glm::mix(PreviousKey.Value, Keys[i].Value, FEEasing::GetEasedFactor(PreviousKey.InterpolationToNextKey, Factor));
		}
	}

	return Keys.back().Value;
}

size_t FECurve::GetKeyCount() const
{
	return Keys.size();
}

FECurveKey FECurve::GetKey(const size_t KeyIndex) const
{
	if (KeyIndex >= Keys.size())
		return FECurveKey();

	return Keys[KeyIndex];
}

size_t FECurve::AddKey(const FECurveKey& NewKey)
{
	// Key goes after keys with the same time, so keys added at one time stay in the order they were added.
	size_t NewKeyIndex = 0;
	while (NewKeyIndex < Keys.size() && Keys[NewKeyIndex].Time <= NewKey.Time)
		NewKeyIndex++;

	Keys.insert(Keys.begin() + NewKeyIndex, NewKey);
	return NewKeyIndex;
}

size_t FECurve::SetKey(const size_t KeyIndex, const FECurveKey& NewKey)
{
	if (KeyIndex >= Keys.size())
		return KeyIndex;

	Keys.erase(Keys.begin() + KeyIndex);
	return AddKey(NewKey);
}

void FECurve::RemoveKey(const size_t KeyIndex)
{
	if (KeyIndex >= Keys.size())
		return;

	Keys.erase(Keys.begin() + KeyIndex);
}

std::vector<float> FECurve::GetEvenlySpacedValues(const size_t SampleCount, const float FirstTime, const float LastTime) const
{
	std::vector<float> Result(SampleCount);
	for (size_t i = 0; i < SampleCount; i++)
	{
		const float Factor = SampleCount > 1 ? static_cast<float>(i) / static_cast<float>(SampleCount - 1) : 0.0f;
		Result[i] = GetValue(glm::mix(FirstTime, LastTime, Factor));
	}

	return Result;
}

Json::Value FECurve::ToJson() const
{
	Json::Value Root;
	Json::Value KeysData(Json::arrayValue);
	for (size_t i = 0; i < Keys.size(); i++)
	{
		Json::Value KeyData;
		KeyData["Time"] = Keys[i].Time;
		KeyData["Value"] = Keys[i].Value;
		KeyData["Interpolation"] = static_cast<int>(Keys[i].InterpolationToNextKey);
		KeysData.append(KeyData);
	}
	Root["Keys"] = KeysData;

	return Root;
}

void FECurve::FromJson(const Json::Value& Root)
{
	if (!Root.isObject() || !Root["Keys"].isArray())
		return;

	Keys.clear();
	const Json::Value& KeysData = Root["Keys"];
	for (Json::ArrayIndex i = 0; i < KeysData.size(); i++)
	{
		FECurveKey Key;
		Key.Time = KeysData[i]["Time"].asFloat();
		Key.Value = KeysData[i]["Value"].asFloat();
		if (KeysData[i].isMember("Interpolation"))
			Key.InterpolationToNextKey = static_cast<FEEasingFunction>(KeysData[i]["Interpolation"].asInt());

		AddKey(Key);
	}
}