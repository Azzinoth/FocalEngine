#pragma once
#include "FECoreIncludes.h"
#include "FERandom.h"
#include "glm/gtc/noise.hpp"

namespace FocalEngine
{
	class FENoise
	{
	public:
		FENoise() = delete;

		// Smooth random number, nearly always between -1 and 1. It is 0 where all coordinates are whole numbers.
		static float GetPerlinNoise(const glm::vec3& Position)
		{
			return glm::perlin(Position);
		}

		// Smooth random vectors with an average length of about 1, they change completely over a distance of about 1.
		// They form swirls and never point to one place from all sides, so things that are moved by them do not gather in clumps.
		static glm::vec3 GetCurlNoise(const glm::vec3& Position)
		{
			const glm::vec3 Cell = glm::floor(Position);
			const glm::vec3 PositionInCell = Position - Cell;
			// Smooth step from 0 to 1 along each axis of the cell and its slope.
			const glm::vec3 Step = PositionInCell * PositionInCell * PositionInCell * (PositionInCell * (PositionInCell * 6.0f - 15.0f) + 10.0f);
			const glm::vec3 StepSlope = 30.0f * PositionInCell * PositionInCell * (PositionInCell * (PositionInCell - 2.0f) + 1.0f);

			glm::vec3 Result = glm::vec3(0.0f);
			for (int i = 0; i < 8; i++)
			{
				const glm::ivec3 Corner = glm::ivec3(i & 1, (i >> 1) & 1, i >> 2);
				const glm::uvec3 CornerPosition = glm::uvec3(glm::ivec3(Cell) + Corner);
				const uint32_t Hash = FERandom::HashNumber(CornerPosition.x + FERandom::HashNumber(CornerPosition.y + FERandom::HashNumber(CornerPosition.z)));
				// Each coordinate is made from 10 bits of the hash and is between -1 and 1.
				const glm::vec3 RandomVector = glm::vec3(Hash & 1023, (Hash >> 10) & 1023, (Hash >> 20) & 1023) / 511.5f - 1.0f;

				const glm::vec3 OffsetFromCorner = PositionInCell - glm::vec3(Corner);
				const glm::vec3 AxisWeights = glm::mix(1.0f - Step, Step, glm::vec3(Corner));
				const glm::vec3 AxisSlopes = StepSlope * (glm::vec3(Corner) * 2.0f - 1.0f);
				const float Weight = AxisWeights.x * AxisWeights.y * AxisWeights.z;
				const glm::vec3 WeightGradient = glm::vec3(AxisSlopes.x * AxisWeights.y * AxisWeights.z, AxisWeights.x * AxisSlopes.y * AxisWeights.z, AxisWeights.x * AxisWeights.y * AxisSlopes.z);

				// Curl of Weight * cross(RandomVector, OffsetFromCorner).
				Result += glm::cross(WeightGradient, glm::cross(RandomVector, OffsetFromCorner)) + 2.0f * Weight * RandomVector;
			}

			return Result;
		}
	};
}