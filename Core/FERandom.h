#pragma once
#include <cstdint>

namespace FocalEngine
{
	class FERandom
	{
	public:
		FERandom() = delete;

		// PCG hash (Jarzynski and Olano, "Hash Functions for GPU Rendering", 2020).
		static uint32_t HashNumber(const uint32_t Number)
		{
			const uint32_t State = Number * 747796405u + 2891336453u;
			const uint32_t Word = ((State >> ((State >> 28u) + 4u)) ^ State) * 277803737u;
			return (Word >> 22u) ^ Word;
		}

		// Number in [0, 1), the same for the same seed and value index.
		static float GetRandomNumberFromSeed(const uint32_t Seed, const uint32_t ValueIndex)
		{
			return static_cast<float>(HashNumber(HashNumber(Seed) + ValueIndex) >> 8) / 16777216.0f;
		}

		static float GetRandomNumberInRange(const uint32_t Seed, const uint32_t ValueIndex, const float Min, const float Max)
		{
			return Min + (Max - Min) * GetRandomNumberFromSeed(Seed, ValueIndex);
		}
	};
}