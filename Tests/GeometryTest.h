#pragma once

#include "../FEngine.h"
#include "gtest/gtest.h"
using namespace FocalEngine;

class FrustumTest : public ::testing::Test
{
protected:
	// With default FOV and aspect ratio the view at distance D from the camera goes from -D to D in both directions.
	FEFrustum CreateFrustum(float NearPlane, float FarPlane, const glm::mat4& CameraWorldMatrix = glm::mat4(1.0f), float FOV = 90.0f, float AspectRatio = 1.0f);

	void ExpectOutside(const FEFrustum& Frustum, const FEAABB& Box, const std::string& BoxName);
	void ExpectIntersecting(const FEFrustum& Frustum, const FEAABB& Box, const std::string& BoxName);
	void ExpectInside(const FEFrustum& Frustum, const FEAABB& Box, const std::string& BoxName);

	FECameraComponent Camera;
};