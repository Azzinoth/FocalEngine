#include "GeometryTest.h"
#include <random>
using namespace FocalEngine;

// Using a fixed seed to make it easier to debug.
#define RANDOM_SEED 42
#define RANDOM_CAMERA_COUNT 500
#define RANDOM_BOX_COUNT 200

FEFrustum FrustumTest::CreateFrustum(const float NearPlane, const float FarPlane, const glm::mat4& CameraWorldMatrix, const float FOV, const float AspectRatio)
{
	Camera.SetFOV(FOV);
	Camera.SetAspectRatio(AspectRatio);
	Camera.SetNearPlane(NearPlane);
	Camera.SetFarPlane(FarPlane);
	// Same matrices as in FECameraSystem::IndividualUpdate.
	Camera.SetViewMatrix(glm::inverse(CameraWorldMatrix));
	Camera.SetProjectionMatrix(glm::perspective(glm::radians(FOV), AspectRatio, NearPlane, FarPlane));
	Camera.UpdateFrustum();

	return Camera.GetFrustum();
}

void FrustumTest::ExpectOutside(const FEFrustum& Frustum, const FEAABB& Box, const std::string& BoxName)
{
	EXPECT_EQ(Frustum.TestAABB(Box), -1) << BoxName;
	EXPECT_FALSE(Frustum.IntersectsAABB(Box)) << BoxName;
	EXPECT_FALSE(Frustum.ContainsAABB(Box)) << BoxName;
}

void FrustumTest::ExpectIntersecting(const FEFrustum& Frustum, const FEAABB& Box, const std::string& BoxName)
{
	EXPECT_EQ(Frustum.TestAABB(Box), 0) << BoxName;
	EXPECT_TRUE(Frustum.IntersectsAABB(Box)) << BoxName;
	EXPECT_FALSE(Frustum.ContainsAABB(Box)) << BoxName;
}

void FrustumTest::ExpectInside(const FEFrustum& Frustum, const FEAABB& Box, const std::string& BoxName)
{
	EXPECT_EQ(Frustum.TestAABB(Box), 1) << BoxName;
	EXPECT_TRUE(Frustum.IntersectsAABB(Box)) << BoxName;
	EXPECT_TRUE(Frustum.ContainsAABB(Box)) << BoxName;
}

TEST_F(FrustumTest, BoxInFrontOfCamera_IsInside)
{
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f);

	ExpectInside(Frustum, FEAABB(glm::vec3(-5.0f, -5.0f, -55.0f), glm::vec3(5.0f, 5.0f, -45.0f)), "Middle of the view");
	ExpectInside(Frustum, FEAABB(glm::vec3(-0.5f, -0.5f, -2.0f), glm::vec3(0.5f, 0.5f, -1.1f)), "Right after the near plane");
	ExpectInside(Frustum, FEAABB(glm::vec3(-90.0f, -90.0f, -99.0f), glm::vec3(90.0f, 90.0f, -91.0f)), "Right before the far plane");
}

TEST_F(FrustumTest, BoxCrossingOnePlane_IsIntersecting)
{
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f);

	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-55.0f, -5.0f, -55.0f), glm::vec3(-45.0f, 5.0f, -45.0f)), "Left plane");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(45.0f, -5.0f, -55.0f), glm::vec3(55.0f, 5.0f, -45.0f)), "Right plane");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-5.0f, -55.0f, -55.0f), glm::vec3(5.0f, -45.0f, -45.0f)), "Bottom plane");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-5.0f, 45.0f, -55.0f), glm::vec3(5.0f, 55.0f, -45.0f)), "Top plane");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-0.5f, -0.5f, -1.5f), glm::vec3(0.5f, 0.5f, -0.5f)), "Near plane");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-5.0f, -5.0f, -105.0f), glm::vec3(5.0f, 5.0f, -95.0f)), "Far plane");
}

TEST_F(FrustumTest, BoxBehindOnePlane_IsOutside)
{
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f);

	ExpectOutside(Frustum, FEAABB(glm::vec3(-75.0f, -5.0f, -55.0f), glm::vec3(-65.0f, 5.0f, -45.0f)), "Left plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(65.0f, -5.0f, -55.0f), glm::vec3(75.0f, 5.0f, -45.0f)), "Right plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-5.0f, -75.0f, -55.0f), glm::vec3(5.0f, -65.0f, -45.0f)), "Bottom plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-5.0f, 65.0f, -55.0f), glm::vec3(5.0f, 75.0f, -45.0f)), "Top plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-0.5f, -0.5f, -0.9f), glm::vec3(0.5f, 0.5f, 0.5f)), "Near plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-5.0f, -5.0f, -115.0f), glm::vec3(5.0f, 5.0f, -105.0f)), "Far plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-5.0f, -5.0f, 45.0f), glm::vec3(5.0f, 5.0f, 55.0f)), "Behind the camera");
}

TEST_F(FrustumTest, BoxWithAllCornersOutside_IsIntersecting)
{
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f);

	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-200.0f), glm::vec3(200.0f)), "Box around the whole view");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-200.0f, -1.0f, -51.0f), glm::vec3(200.0f, 1.0f, -49.0f)), "Beam across the view");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-200.0f, -200.0f, -51.0f), glm::vec3(200.0f, 200.0f, -49.0f)), "Wall across the view");
}

TEST_F(FrustumTest, MovedAndRotatedCamera)
{
	// Camera at (10, 20, 30) looks along -X.
	const glm::mat4 CameraWorldMatrix = glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(10.0f, 20.0f, 30.0f)), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f, CameraWorldMatrix);

	ExpectInside(Frustum, FEAABB(glm::vec3(-40.0f, 20.0f, 30.0f), 10.0f), "In front of the camera");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-40.0f, 20.0f, 80.0f), 10.0f), "On the side plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-40.0f, 20.0f, 100.0f), 10.0f), "Behind the side plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(60.0f, 20.0f, 30.0f), 10.0f), "Behind the camera");
}

TEST_F(FrustumTest, SwappedClipPlanes_BoxTestStillWorks)
{
	// Wrong camera setting, near plane should always be closer than far plane.
	const FEFrustum Frustum = CreateFrustum(100.0f, 1.0f);

	ExpectInside(Frustum, FEAABB(glm::vec3(-5.0f, -5.0f, -55.0f), glm::vec3(5.0f, 5.0f, -45.0f)), "Middle of the view");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-5.0f, -5.0f, -115.0f), glm::vec3(5.0f, 5.0f, -105.0f)), "Behind the view");
}

TEST_F(FrustumTest, BoxBesideFarCorner_IsOutside)
{
	// Widest part of the view is at the far plane, from -100 to 100.
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f);

	ExpectOutside(Frustum, FEAABB(glm::vec3(105.0f, -10.0f, -120.0f), glm::vec3(130.0f, 10.0f, -95.0f)), "Right of the far corner");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(95.0f, -10.0f, -120.0f), glm::vec3(130.0f, 10.0f, -95.0f)), "On the far corner");
}

TEST_F(FrustumTest, FloorBelowView_IsOutside)
{
	// Camera is 2 units above the floor and looks up by 60 degrees, so everything it sees is higher than the camera.
	const glm::mat4 CameraWorldMatrix = glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 2.0f, 0.0f)), glm::radians(60.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f, CameraWorldMatrix);

	ExpectOutside(Frustum, FEAABB(glm::vec3(-50.0f, -1.0f, -50.0f), glm::vec3(50.0f, 0.0f, 50.0f)), "Floor");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-50.0f, -1.0f, -50.0f), glm::vec3(50.0f, 10.0f, 50.0f)), "Floor that reaches into the view");
}

TEST_F(FrustumTest, BeamAboveRolledView_IsOutside)
{
	// Camera is rolled by 45 degrees, so the top of the view is an edge, at distance 5 its height is 5 * sqrt(2) = 7.07.
	const glm::mat4 CameraWorldMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f, CameraWorldMatrix);

	ExpectOutside(Frustum, FEAABB(glm::vec3(-10.0f, 7.2f, -5.0f), glm::vec3(10.0f, 9.0f, -1.0f)), "Beam above the edge");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-10.0f, 6.9f, -5.0f), glm::vec3(10.0f, 9.0f, -1.0f)), "Beam that touches the edge");
}

TEST_F(FrustumTest, EmptyBox_IsOutside)
{
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f);

	ExpectOutside(Frustum, FEAABB(glm::vec3(5.0f, 5.0f, -45.0f), glm::vec3(-5.0f, -5.0f, -55.0f)), "Min is bigger than Max");
}

TEST_F(FrustumTest, BoxWithNaN_IsNotInside)
{
	const FEFrustum Frustum = CreateFrustum(1.0f, 100.0f);
	const glm::vec3 PointWithNaN = glm::vec3(std::numeric_limits<float>::quiet_NaN());

	EXPECT_FALSE(Frustum.ContainsPoint(PointWithNaN));
	EXPECT_FALSE(Frustum.ContainsAABB(FEAABB(PointWithNaN, PointWithNaN)));
}

TEST_F(FrustumTest, DefaultClipPlanes_FarPlaneIsExact)
{
	const FEFrustum Frustum = CreateFrustum(0.01f, 5000.0f);

	ExpectInside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -4995.0f), glm::vec3(1.0f, 1.0f, -4990.0f)), "Before the far plane");
	ExpectIntersecting(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -5005.0f), glm::vec3(1.0f, 1.0f, -4995.0f)), "On the far plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -5010.0f), glm::vec3(1.0f, 1.0f, -5005.0f)), "Behind the far plane");
}

TEST_F(FrustumTest, VerySmallNearPlane_VisibleBoxIsNotLost)
{
	const FEFrustum Frustum = CreateFrustum(0.00001f, 40.0f);

	ExpectInside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -39.0f), glm::vec3(1.0f, 1.0f, -37.0f)), "Before the far plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -43.0f), glm::vec3(1.0f, 1.0f, -41.0f)), "Behind the far plane");
}

TEST_F(FrustumTest, FarPlaneMissingInProjectionMatrix_VisibleBoxIsNotLost)
{
	// Far plane is so much bigger than near plane that float projection matrix is the same as for infinite far plane.
	const FEFrustum Frustum = CreateFrustum(0.0001f, 5000.0f);

	ExpectInside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -11.0f), glm::vec3(1.0f, 1.0f, -9.0f)), "Close to the camera");
	ExpectInside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -4995.0f), glm::vec3(1.0f, 1.0f, -4990.0f)), "Before the far plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -5010.0f), glm::vec3(1.0f, 1.0f, -5005.0f)), "Behind the far plane");
}

TEST_F(FrustumTest, ScaledCameraParent_VisibleBoxIsNotLost)
{
	const FEFrustum Frustum = CreateFrustum(0.01f, 5000.0f, glm::scale(glm::mat4(1.0f), glm::vec3(100.0f)));

	ExpectInside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, -11.0f), glm::vec3(1.0f, 1.0f, -9.0f)), "In front of the camera");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, 9.0f), glm::vec3(1.0f, 1.0f, 11.0f)), "Behind the camera");
}

TEST_F(FrustumTest, CameraInScene_FarPlaneIsExact)
{
	FEScene* CurrentScene = SCENE_MANAGER.CreateScene("FrustumTestScene", FEUUID(), FESceneFlag::Active | FESceneFlag::Renderable);
	FEEntity* CameraEntity = CurrentScene->CreateEntity("Camera");
	CameraEntity->AddComponent<FECameraComponent>();

	// Force update
	ENGINE.BeginFrame();
	ENGINE.Render();
	ENGINE.EndFrame();

	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();
	CameraComponent.UpdateFrustum();
	const FEFrustum Frustum = CameraComponent.GetFrustum();

	const float FarPlanePosition = -CameraComponent.GetFarPlane();
	ExpectInside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, FarPlanePosition + 5.0f), glm::vec3(1.0f, 1.0f, FarPlanePosition + 10.0f)), "Before the far plane");
	ExpectOutside(Frustum, FEAABB(glm::vec3(-1.0f, -1.0f, FarPlanePosition - 10.0f), glm::vec3(1.0f, 1.0f, FarPlanePosition - 5.0f)), "Behind the far plane");

	SCENE_MANAGER.DeleteScene(CurrentScene->GetID());
}

TEST_F(FrustumTest, GetCorners)
{
	const float NearPlane = 1.0f;
	const float FarPlane = 100.0f;
	const std::optional<std::array<glm::vec3, 8>> Corners = CreateFrustum(NearPlane, FarPlane).GetCorners();
	ASSERT_TRUE(Corners.has_value());

	for (size_t i = 0; i < Corners->size(); i++)
	{
		const float Distance = (i & 4) ? FarPlane : NearPlane;
		const glm::vec3 Expected = glm::vec3((i & 1) ? Distance : -Distance, (i & 2) ? Distance : -Distance, -Distance);
		for (int Axis = 0; Axis < 3; Axis++)
			EXPECT_NEAR((*Corners)[i][Axis], Expected[Axis], Distance * 1e-5f) << "Corner " << i << " [" << Axis << "]";
	}

	// All planes of a default frustum are the same.
	EXPECT_FALSE(FEFrustum().GetCorners().has_value());
}

// *********** Random boxes, compared with a slower test in double precision ***********

using VolumeCorners = std::array<glm::dvec3, 8>;
using VolumePlanes = std::array<glm::dvec4, 6>;

static bool DoesLineEnterVolume(const glm::dvec3& Start, const glm::dvec3& End, const VolumePlanes& Planes)
{
	double EnterPosition = 0.0;
	double LeavePosition = 1.0;
	for (const glm::dvec4& Plane : Planes)
	{
		const double StartDistance = glm::dot(Plane, glm::dvec4(Start, 1.0));
		const double EndDistance = glm::dot(Plane, glm::dvec4(End, 1.0));
		if (StartDistance < 0.0 && EndDistance < 0.0)
			return false;

		if (StartDistance < 0.0)
		{
			EnterPosition = std::max(EnterPosition, StartDistance / (StartDistance - EndDistance));
		}
		else if (EndDistance < 0.0)
		{
			LeavePosition = std::min(LeavePosition, StartDistance / (StartDistance - EndDistance));
		}
	}

	return EnterPosition <= LeavePosition;
}

// Two corners are connected by an edge if their indices differ in only one bit, for example 0 and 1, 0 and 2, 0 and 4.
static bool DoesAnyEdgeEnterVolume(const VolumeCorners& Corners, const VolumePlanes& Planes)
{
	for (size_t i = 0; i < Corners.size(); i++)
	{
		for (size_t Bit = 1; Bit < Corners.size(); Bit *= 2)
		{
			if ((i & Bit) == 0 && DoesLineEnterVolume(Corners[i], Corners[i + Bit], Planes))
				return true;
		}
	}

	return false;
}

struct ExactFrustum
{
	VolumeCorners Corners;
	VolumePlanes Planes;

	ExactFrustum(const double NearPlane, const double FarPlane, const glm::dmat4& CameraWorldMatrix, const double FOV, const double AspectRatio)
	{
		const double SlopeY = std::tan(glm::radians(FOV) / 2.0);
		const double SlopeX = SlopeY * AspectRatio;
		for (size_t i = 0; i < Corners.size(); i++)
		{
			const double Distance = (i & 4) ? FarPlane : NearPlane;
			Corners[i] = CameraWorldMatrix * glm::dvec4((i & 1) ? SlopeX * Distance : -SlopeX * Distance, (i & 2) ? SlopeY * Distance : -SlopeY * Distance, -Distance, 1.0);
		}

		const glm::dmat4 PlaneFromViewToWorld = glm::transpose(glm::inverse(CameraWorldMatrix));
		Planes = { PlaneFromViewToWorld * glm::dvec4(1.0, 0.0, -SlopeX, 0.0), PlaneFromViewToWorld * glm::dvec4(-1.0, 0.0, -SlopeX, 0.0),
				   PlaneFromViewToWorld * glm::dvec4(0.0, 1.0, -SlopeY, 0.0), PlaneFromViewToWorld * glm::dvec4(0.0, -1.0, -SlopeY, 0.0),
				   PlaneFromViewToWorld * glm::dvec4(0.0, 0.0, -1.0, -NearPlane), PlaneFromViewToWorld * glm::dvec4(0.0, 0.0, 1.0, FarPlane) };
	}

	// Two convex volumes have a common point if an edge of one of them enters the other one.
	bool IsBoxVisible(const glm::dvec3& Min, const glm::dvec3& Max) const
	{
		VolumeCorners BoxCorners;
		for (size_t i = 0; i < BoxCorners.size(); i++)
			BoxCorners[i] = glm::dvec3((i & 1) ? Max.x : Min.x, (i & 2) ? Max.y : Min.y, (i & 4) ? Max.z : Min.z);

		const VolumePlanes BoxPlanes = { glm::dvec4(1.0, 0.0, 0.0, -Min.x), glm::dvec4(-1.0, 0.0, 0.0, Max.x),
										 glm::dvec4(0.0, 1.0, 0.0, -Min.y), glm::dvec4(0.0, -1.0, 0.0, Max.y),
										 glm::dvec4(0.0, 0.0, 1.0, -Min.z), glm::dvec4(0.0, 0.0, -1.0, Max.z) };

		return DoesAnyEdgeEnterVolume(BoxCorners, Planes) || DoesAnyEdgeEnterVolume(Corners, BoxPlanes);
	}
};

TEST_F(FrustumTest, RandomBoxes_MatchExactTest)
{
	std::mt19937 RandomEngine(RANDOM_SEED);
	const auto GetRandom = [&RandomEngine](const float Min, const float Max) { return std::uniform_real_distribution<float>(Min, Max)(RandomEngine); };
	const auto GetRandomVector = [&GetRandom](const float Min, const float Max) {
		const float X = GetRandom(Min, Max);
		const float Y = GetRandom(Min, Max);
		return glm::vec3(X, Y, GetRandom(Min, Max));
	};

	const float NearPlane = 0.1f;
	const float FarPlane = 100.0f;
	// Boxes closer than this to the border of the view are skipped, there rounding decides.
	const double BorderSize = 0.01;

	int VisibleBoxes = 0;
	int HiddenBoxes = 0;
	int VisibleBoxesOutside = 0;
	int HiddenBoxesNotOutside = 0;
	for (int i = 0; i < RANDOM_CAMERA_COUNT; i++)
	{
		const float FOV = GetRandom(30.0f, 100.0f);
		const float AspectRatio = GetRandom(0.6f, 2.2f);
		const glm::vec3 CameraPosition = GetRandomVector(-100.0f, 100.0f);
		const glm::vec3 RotationAxis = glm::normalize(GetRandomVector(0.1f, 1.0f));
		const glm::mat4 CameraWorldMatrix = glm::rotate(glm::translate(glm::mat4(1.0f), CameraPosition), GetRandom(0.0f, 6.28f), RotationAxis);

		const FEFrustum Frustum = CreateFrustum(NearPlane, FarPlane, CameraWorldMatrix, FOV, AspectRatio);
		const ExactFrustum Exact(NearPlane, FarPlane, CameraWorldMatrix, FOV, AspectRatio);
		for (int j = 0; j < RANDOM_BOX_COUNT; j++)
		{
			const glm::vec3 Center = CameraPosition + GetRandomVector(-110.0f, 110.0f);
			const glm::vec3 HalfSize = GetRandomVector(0.1f, 20.0f);
			const FEAABB Box(Center - HalfSize, Center + HalfSize);

			const bool bVisible = Exact.IsBoxVisible(glm::dvec3(Box.GetMin()) + BorderSize, glm::dvec3(Box.GetMax()) - BorderSize);
			if (bVisible != Exact.IsBoxVisible(glm::dvec3(Box.GetMin()) - BorderSize, glm::dvec3(Box.GetMax()) + BorderSize))
				continue;

			const bool bOutside = Frustum.TestAABB(Box) == -1;
			if (bVisible)
			{
				VisibleBoxes++;
				if (bOutside)
					VisibleBoxesOutside++;
			}
			else
			{
				HiddenBoxes++;
				if (!bOutside)
					HiddenBoxesNotOutside++;
			}
		}
	}

	EXPECT_GT(VisibleBoxes, 10000);
	EXPECT_GT(HiddenBoxes, 10000);
	EXPECT_EQ(VisibleBoxesOutside, 0) << "of " << VisibleBoxes;
	EXPECT_EQ(HiddenBoxesNotOutside, 0) << "of " << HiddenBoxes;
}