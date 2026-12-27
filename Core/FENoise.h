#pragma once
#include "FECoreIncludes.h"
#include "FERandom.h"
#include "glm/gtc/noise.hpp"

namespace FocalEngine
{
	class FENoise
	{
		struct FEGridCellCorner
		{
			glm::vec3 RandomVector;
			glm::vec3 OffsetFromCorner;
			float Weight;
			glm::vec3 WeightGradient;
		};

		// Each coordinate is made from 10 bits of the hash and is between -1 and 1.
		static glm::vec3 GetRandomVectorFromHash(const uint32_t Hash)
		{
			return glm::vec3(Hash & 1023, (Hash >> 10) & 1023, (Hash >> 20) & 1023) / 511.5f - 1.0f;
		}

		// Calls Function for 8 corners of the grid cell with Position, weights of all corners together are 1.
		template<typename FunctionType>
		static void ForEachCornerOfGridCell(const glm::vec3& Position, const FunctionType& Function)
		{
			const glm::vec3 Cell = glm::floor(Position);
			const glm::vec3 PositionInCell = Position - Cell;
			// Smooth step from 0 to 1 along each axis of the cell and its slope.
			const glm::vec3 Step = PositionInCell * PositionInCell * PositionInCell * (PositionInCell * (PositionInCell * 6.0f - 15.0f) + 10.0f);
			const glm::vec3 StepSlope = 30.0f * PositionInCell * PositionInCell * (PositionInCell * (PositionInCell - 2.0f) + 1.0f);

			for (int i = 0; i < 8; i++)
			{
				const glm::ivec3 Corner = glm::ivec3(i & 1, (i >> 1) & 1, i >> 2);
				const glm::uvec3 CornerPosition = glm::uvec3(glm::ivec3(Cell) + Corner);
				const glm::vec3 AxisWeights = glm::mix(1.0f - Step, Step, glm::vec3(Corner));
				const glm::vec3 AxisSlopes = StepSlope * (glm::vec3(Corner) * 2.0f - 1.0f);

				FEGridCellCorner CellCorner;
				CellCorner.RandomVector = GetRandomVectorFromHash(FERandom::HashNumber(CornerPosition.x + FERandom::HashNumber(CornerPosition.y + FERandom::HashNumber(CornerPosition.z))));
				CellCorner.OffsetFromCorner = PositionInCell - glm::vec3(Corner);
				CellCorner.Weight = AxisWeights.x * AxisWeights.y * AxisWeights.z;
				CellCorner.WeightGradient = glm::vec3(AxisSlopes.x * AxisWeights.y * AxisWeights.z, AxisWeights.x * AxisSlopes.y * AxisWeights.z, AxisWeights.x * AxisWeights.y * AxisSlopes.z);
				Function(CellCorner);
			}
		}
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
			glm::vec3 Result = glm::vec3(0.0f);
			ForEachCornerOfGridCell(Position, [&Result](const FEGridCellCorner& Corner)
			{
				// Curl of Weight * cross(RandomVector, OffsetFromCorner).
				Result += glm::cross(Corner.WeightGradient, glm::cross(Corner.RandomVector, Corner.OffsetFromCorner)) + 2.0f * Corner.Weight * Corner.RandomVector;
			});

			return Result;
		}

		// Same as curl noise, but the swirls lie flat and Y of the result is always 0.
		static glm::vec3 GetHorizontalCurlNoise(const glm::vec3& Position)
		{
			glm::vec3 Gradient = glm::vec3(0.0f);
			ForEachCornerOfGridCell(Position, [&Gradient](const FEGridCellCorner& Corner)
			{
				// Gradient of Weight * dot(RandomVector, OffsetFromCorner).
				Gradient += Corner.WeightGradient * glm::dot(Corner.RandomVector, Corner.OffsetFromCorner) + Corner.Weight * Corner.RandomVector;
			});

			const float ScaleToAverageLength = 1.7f;
			return glm::vec3(Gradient.z, 0.0f, -Gradient.x) * ScaleToAverageLength;
		}

		// Smooth random vectors with an average length of about 1.
		// In some places they point to each other, things that are moved by them gather in streams there.
		static glm::vec3 GetVectorNoise(const glm::vec3& Position)
		{
			glm::vec3 Result = glm::vec3(0.0f);
			ForEachCornerOfGridCell(Position, [&Result](const FEGridCellCorner& Corner)
			{
				Result += Corner.Weight * Corner.RandomVector;
			});

			const float ScaleToAverageLength = 1.7f;
			return Result * ScaleToAverageLength;
		}

		// Smooth random vector that changes with time, its average length is about 1. It changes completely when Time grows by 1.
		// Vectors of different seeds have nothing in common.
		static glm::vec3 GetVectorNoiseOverTime(const uint32_t Seed, const float Time)
		{
			// With the inverted seed result has nothing in common with other random values that are made from Seed.
			const uint32_t InvertedSeed = ~Seed;
			// Without the random start vectors of all seeds would change at the same moments.
			const float TimeFromRandomStart = Time + FERandom::GetRandomNumberFromSeed(InvertedSeed, 0);
			const float WholeTime = std::floor(TimeFromRandomStart);
			const uint32_t FirstVectorIndex = static_cast<uint32_t>(static_cast<int>(WholeTime));
			const uint32_t HashOfSeed = FERandom::HashNumber(InvertedSeed);
			const glm::vec3 FirstVector = GetRandomVectorFromHash(FERandom::HashNumber(HashOfSeed + FirstVectorIndex + 1));
			const glm::vec3 SecondVector = GetRandomVectorFromHash(FERandom::HashNumber(HashOfSeed + FirstVectorIndex + 2));

			const float ScaleToAverageLength = 1.35f;
			return glm::mix(FirstVector, SecondVector, glm::smoothstep(0.0f, 1.0f, TimeFromRandomStart - WholeTime)) * ScaleToAverageLength;
		}
	};
}