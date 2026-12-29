#include "FEFrustum.h"
using namespace FocalEngine;

std::vector<float> FEFrustum::GetAllPlanesCoefficients() const
{
	std::vector<float> Coefficients;

	glm::vec4 RightPlaneCoefficients = RightPlane.GetGeneralFormCoefficients();
	Coefficients.push_back(RightPlaneCoefficients.x);
	Coefficients.push_back(RightPlaneCoefficients.y);
	Coefficients.push_back(RightPlaneCoefficients.z);
	Coefficients.push_back(RightPlaneCoefficients.w);

	glm::vec4 LeftPlaneCoefficients = LeftPlane.GetGeneralFormCoefficients();
	Coefficients.push_back(LeftPlaneCoefficients.x);
	Coefficients.push_back(LeftPlaneCoefficients.y);
	Coefficients.push_back(LeftPlaneCoefficients.z);
	Coefficients.push_back(LeftPlaneCoefficients.w);

	glm::vec4 BottomPlaneCoefficients = BottomPlane.GetGeneralFormCoefficients();
	Coefficients.push_back(BottomPlaneCoefficients.x);
	Coefficients.push_back(BottomPlaneCoefficients.y);
	Coefficients.push_back(BottomPlaneCoefficients.z);
	Coefficients.push_back(BottomPlaneCoefficients.w);

	glm::vec4 TopPlaneCoefficients = TopPlane.GetGeneralFormCoefficients();
	Coefficients.push_back(TopPlaneCoefficients.x);
	Coefficients.push_back(TopPlaneCoefficients.y);
	Coefficients.push_back(TopPlaneCoefficients.z);
	Coefficients.push_back(TopPlaneCoefficients.w);

	glm::vec4 FarPlaneCoefficients = FarPlane.GetGeneralFormCoefficients();
	Coefficients.push_back(FarPlaneCoefficients.x);
	Coefficients.push_back(FarPlaneCoefficients.y);
	Coefficients.push_back(FarPlaneCoefficients.z);
	Coefficients.push_back(FarPlaneCoefficients.w);

	glm::vec4 NearPlaneCoefficients = NearPlane.GetGeneralFormCoefficients();
	Coefficients.push_back(NearPlaneCoefficients.x);
	Coefficients.push_back(NearPlaneCoefficients.y);
	Coefficients.push_back(NearPlaneCoefficients.z);
	Coefficients.push_back(NearPlaneCoefficients.w);

	return Coefficients;
}

std::vector<FELine> FEFrustum::GetFrustumLines(glm::vec3 Color, float LineWidth) const
{
	std::vector<FELine> Result;

	// Frustum could be drawn in different ways, this particular way is not most efficient.
	// But I wanted to try out geometric approach to draw frustum.

	// In frustum, we have 6 planes. We can find intersection of 3 planes to get 8 corners of frustum.
	// Then we can draw lines between these corners to get frustum.

	// Draw near plane
	std::optional<glm::vec3> IntersectionPoint = NearPlane.DoesIntersectPlanes(TopPlane, RightPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 NearTopRight = IntersectionPoint.value();

	IntersectionPoint = NearPlane.DoesIntersectPlanes(BottomPlane, RightPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 NearBottomRight = IntersectionPoint.value();

	IntersectionPoint = NearPlane.DoesIntersectPlanes(TopPlane, LeftPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 NearTopLeft = IntersectionPoint.value();

	IntersectionPoint = NearPlane.DoesIntersectPlanes(BottomPlane, LeftPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 NearBottomLeft = IntersectionPoint.value();

	// After we have 4 corners of near plane, we can add lines between them.
	Result.push_back(FELine(NearTopRight, NearTopLeft, Color, LineWidth));
	Result.push_back(FELine(NearTopLeft, NearBottomLeft, Color, LineWidth));
	Result.push_back(FELine(NearBottomLeft, NearBottomRight, Color, LineWidth));
	Result.push_back(FELine(NearBottomRight, NearTopRight, Color, LineWidth));

	// Find far plane corners
	IntersectionPoint = FarPlane.DoesIntersectPlanes(TopPlane, RightPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 FarTopRight = IntersectionPoint.value();

	IntersectionPoint = FarPlane.DoesIntersectPlanes(BottomPlane, RightPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 FarBottomRight = IntersectionPoint.value();

	IntersectionPoint = FarPlane.DoesIntersectPlanes(TopPlane, LeftPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 FarTopLeft = IntersectionPoint.value();

	IntersectionPoint = FarPlane.DoesIntersectPlanes(BottomPlane, LeftPlane);
	if (!IntersectionPoint.has_value())
	{
		// With proper frustum, this should never happen.
		LOG.Add("Incorrect frustum planes in FEFrustum::GetFrustumLines", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return Result;
	}
	glm::vec3 FarBottomLeft = IntersectionPoint.value();

	// Add lines between far plane corners
	Result.push_back(FELine(FarTopRight, FarTopLeft, Color, LineWidth));
	Result.push_back(FELine(FarTopLeft, FarBottomLeft, Color, LineWidth));
	Result.push_back(FELine(FarBottomLeft, FarBottomRight, Color, LineWidth));
	Result.push_back(FELine(FarBottomRight, FarTopRight, Color, LineWidth));

	// Add lines between near and far plane corners
	Result.push_back(FELine(NearTopRight, FarTopRight, Color, LineWidth));
	Result.push_back(FELine(NearTopLeft, FarTopLeft, Color, LineWidth));
	Result.push_back(FELine(NearBottomLeft, FarBottomLeft, Color, LineWidth));
	Result.push_back(FELine(NearBottomRight, FarBottomRight, Color, LineWidth));

	return Result;
}

std::optional<std::array<glm::vec3, 8>> FEFrustum::GetCorners() const
{
	std::array<glm::vec3, 8> Corners;
	for (size_t i = 0; i < Corners.size(); i++)
	{
		const FEPlane<float>& HorizontalPlane = (i & 1) ? RightPlane : LeftPlane;
		const FEPlane<float>& VerticalPlane = (i & 2) ? TopPlane : BottomPlane;
		const FEPlane<float>& DepthPlane = (i & 4) ? FarPlane : NearPlane;

		const std::optional<glm::vec3> Corner = DepthPlane.DoesIntersectPlanes(VerticalPlane, HorizontalPlane);
		if (!Corner.has_value())
			return std::nullopt;

		Corners[i] = Corner.value();
	}

	for (size_t i = 0; i < 4; i++)
	{
		const glm::vec3 SideEdge = Corners[i + 4] - Corners[i];
		if (!(glm::dot(SideEdge, NearPlane.GetNormal()) > 0.0f && glm::dot(SideEdge, FarPlane.GetNormal()) < 0.0f))
			return std::nullopt;
	}

	return Corners;
}

bool FEFrustum::ContainsPoint(const glm::vec3& Point) const
{
	// A point is inside the frustum if it is on the positive side of all planes
	const FEPlane<float>* Planes[6] = { &LeftPlane, &RightPlane, &BottomPlane, &TopPlane, &NearPlane, &FarPlane };
	for (const FEPlane<float>* Plane : Planes)
	{
		if (!(Plane->SignedDistanceTo(Point) >= 0.0f))
			return false;
	}

	return true;
}

static bool IsSeparatingAxis(const glm::vec3& Axis, const std::array<glm::vec3, 8>& LocalCorners, const glm::vec3& BoxHalfSize)
{
	float SmallestProjection = glm::dot(Axis, LocalCorners[0]);
	float LargestProjection = SmallestProjection;
	for (size_t i = 1; i < LocalCorners.size(); i++)
	{
		const float Projection = glm::dot(Axis, LocalCorners[i]);
		SmallestProjection = std::min(SmallestProjection, Projection);
		LargestProjection = std::max(LargestProjection, Projection);
	}

	const float ProjectedHalfSize = glm::dot(glm::abs(Axis), BoxHalfSize);
	return SmallestProjection > ProjectedHalfSize || LargestProjection < -ProjectedHalfSize;
}

int FEFrustum::TestAABB(const FEAABB& Box) const
{
	const glm::vec3 Min = Box.GetMin();
	const glm::vec3 Max = Box.GetMax();

	// Empty box
	if (Min.x > Max.x || Min.y > Max.y || Min.z > Max.z)
		return -1; // Outside

	bool bFullyInside = true;
	const FEPlane<float>* Planes[6] = { &LeftPlane, &RightPlane, &BottomPlane, &TopPlane, &NearPlane, &FarPlane };
	for (int i = 0; i < 6; i++)
	{
		const glm::vec3 Normal = Planes[i]->GetNormal();

		// Find the positive vertex (furthest along plane normal)
		glm::vec3 PositiveVertex;
		PositiveVertex.x = (Normal.x >= 0) ? Max.x : Min.x;
		PositiveVertex.y = (Normal.y >= 0) ? Max.y : Min.y;
		PositiveVertex.z = (Normal.z >= 0) ? Max.z : Min.z;

		// Find the negative vertex (furthest against plane normal)
		glm::vec3 NegativeVertex;
		NegativeVertex.x = (Normal.x >= 0) ? Min.x : Max.x;
		NegativeVertex.y = (Normal.y >= 0) ? Min.y : Max.y;
		NegativeVertex.z = (Normal.z >= 0) ? Min.z : Max.z;

		// If positive vertex is outside, the entire box is outside
		if (Planes[i]->SignedDistanceTo(PositiveVertex) < 0)
			return -1; // Outside

		// If negative vertex is outside, the box is not fully inside
		if (!(Planes[i]->SignedDistanceTo(NegativeVertex) >= 0))
			bFullyInside = false;
	}

	if (bFullyInside)
		return 1; // Fully inside

	if (ContainsPoint(Min * 0.5f + Max * 0.5f))
		return 0; // Intersecting

	// The box can still be separated by one of its sides or by a pair of edges
	const std::optional<std::array<glm::vec3, 8>> FrustumCorners = GetCorners();
	if (!FrustumCorners.has_value())
		return 0; // Intersecting

	std::array<glm::vec3, 8> Corners = FrustumCorners.value();
	glm::vec3 CornersMin = Corners[0];
	glm::vec3 CornersMax = Corners[0];
	for (size_t i = 1; i < Corners.size(); i++)
	{
		CornersMin = glm::min(CornersMin, Corners[i]);
		CornersMax = glm::max(CornersMax, Corners[i]);
	}

	const glm::vec3 LargestCoordinates = glm::max(glm::abs(CornersMin), glm::abs(CornersMax));
	const float RoundingMargin = std::max({ LargestCoordinates.x, LargestCoordinates.y, LargestCoordinates.z }) * 1e-6f;

	const glm::vec3 ClippedMin = glm::max(Min, CornersMin) - RoundingMargin;
	const glm::vec3 ClippedMax = glm::min(Max, CornersMax) + RoundingMargin;
	if (ClippedMin.x > ClippedMax.x || ClippedMin.y > ClippedMax.y || ClippedMin.z > ClippedMax.z)
		return -1; // Outside

	const glm::vec3 ClippedCenter = (ClippedMin + ClippedMax) * 0.5f;
	const glm::vec3 ClippedHalfSize = (ClippedMax - ClippedMin) * 0.5f;
	for (glm::vec3& Corner : Corners)
		Corner -= ClippedCenter;

	const glm::vec3 BoxEdges[3] = { glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f) };
	const glm::vec3 FrustumEdges[6] = { Corners[5] - Corners[4], Corners[6] - Corners[4],
										Corners[4] - Corners[0], Corners[5] - Corners[1], Corners[6] - Corners[2], Corners[7] - Corners[3] };
	for (const glm::vec3& FrustumEdge : FrustumEdges)
	{
		for (const glm::vec3& BoxEdge : BoxEdges)
		{
			if (IsSeparatingAxis(glm::cross(BoxEdge, FrustumEdge), Corners, ClippedHalfSize))
				return -1; // Outside
		}
	}

	return 0; // Intersecting
}

bool FEFrustum::IntersectsAABB(const FEAABB& Box) const
{
	return TestAABB(Box) != -1;
}

bool FEFrustum::ContainsAABB(const FEAABB& Box) const
{
	return TestAABB(Box) == 1;
}