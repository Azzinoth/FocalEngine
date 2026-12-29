#pragma once

#include "FEAABB.h"

namespace FocalEngine
{
	struct FEFrustum
	{
		FEPlane<float> LeftPlane;
		FEPlane<float> RightPlane;
		FEPlane<float> BottomPlane;
		FEPlane<float> TopPlane;
		FEPlane<float> NearPlane;
		FEPlane<float> FarPlane;

		std::vector<float> GetAllPlanesCoefficients() const;
		std::vector<FELine> GetFrustumLines(glm::vec3 Color, float LineWidth) const;

		// Order of corners on the near plane: 0 = left bottom, 1 = right bottom, 2 = left top, 3 = right top
		// Corners 4, 5, 6, 7 are in the same order on the far plane
		std::optional<std::array<glm::vec3, 8>> GetCorners() const;

		bool ContainsPoint(const glm::vec3& Point) const;

		// Check if an AABB intersects or is inside the frustum
		// Returns: -1 = outside, 0 = intersecting, 1 = fully inside
		int TestAABB(const FEAABB& Box) const;
		bool IntersectsAABB(const FEAABB& Box) const;
		bool ContainsAABB(const FEAABB& Box) const;
	};
}