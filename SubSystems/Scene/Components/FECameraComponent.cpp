#include "FECameraComponent.h"
#include "../ResourceManager/FEResourceManager.h"
#include "Systems/FECameraSystem.h"
#include "../../../FEngine.h"
using namespace FocalEngine;

FECameraComponent::FECameraComponent()
{
	Viewport = new FEViewport();
}

bool FECameraComponent::IsMainCamera() const
{
	return bIsMainCamera;
}

glm::mat4 FECameraComponent::GetViewMatrix() const
{
	return ViewMatrix;
}

void FECameraComponent::SetViewMatrix(const glm::mat4 NewViewMatrix)
{
	ViewMatrix = NewViewMatrix;
}

glm::mat4 FECameraComponent::GetProjectionMatrix() const
{
	return ProjectionMatrix;
}

void FECameraComponent::SetProjectionMatrix(const glm::mat4 NewProjectionMatrix)
{
	ProjectionMatrix = NewProjectionMatrix;
}

glm::vec3 FECameraComponent::GetUp() const
{
	return glm::normalize(glm::vec3(glm::vec4(0.0f, 1.0f, 0.0f, 0.0f) * ViewMatrix));
}

glm::vec3 FECameraComponent::GetForward() const
{
	return glm::normalize(glm::vec3(glm::vec4(0.0f, 0.0f, -1.0f, 0.0f) * ViewMatrix));
}

glm::vec3 FECameraComponent::GetRight() const
{
	return glm::normalize(glm::vec3(glm::vec4(1.0f, 0.0f, 0.0f, 0.0f) * ViewMatrix));
}

bool FECameraComponent::IsActive() const
{
	return bIsActive;
}

void FECameraComponent::SetActive(const bool bActive)
{
	bIsActive = bActive;
}

bool FECameraComponent::IsRenderingEnabled() const
{
	return bRenderingEnabled;
}

void FECameraComponent::SetRenderingEnabled(const bool bEnabled)
{
	bRenderingEnabled = bEnabled;
}

float FECameraComponent::GetFOV() const
{
	return FOV;
}

void FECameraComponent::SetFOV(const float FOV)
{
	this->FOV = FOV;
}

float FECameraComponent::GetNearPlane() const
{
	return NearPlane;
}

void FECameraComponent::SetNearPlane(const float NearPlane)
{
	this->NearPlane = NearPlane;
}

float FECameraComponent::GetFarPlane() const
{
	return FarPlane;
}

void FECameraComponent::SetFarPlane(const float FarPlane)
{
	this->FarPlane = FarPlane;
}

float FECameraComponent::GetAspectRatio() const
{
	return AspectRatio;
}

void FECameraComponent::SetAspectRatio(const float AspectRatio)
{
	this->AspectRatio = AspectRatio;
}

bool FECameraComponent::IsClearColorEnabled() const
{
	return bClearColorEnabled;
}

void FECameraComponent::SetIsClearColorEnabled(const bool bEnabled)
{
	bClearColorEnabled = bEnabled;
}

glm::vec4 FECameraComponent::GetClearColor() const
{
	return ClearColor;
}

void FECameraComponent::SetClearColor(glm::vec4 NewClearColor)
{
	ClearColor = NewClearColor;
}

float FECameraComponent::GetGamma() const
{
	return Gamma;
}

void FECameraComponent::SetGamma(const float Gamma)
{
	this->Gamma = Gamma;
}

float FECameraComponent::GetExposure() const
{
	return Exposure;
}

void FECameraComponent::SetExposure(const float Exposure)
{
	this->Exposure = Exposure;
}

bool FECameraComponent::IsProjectionMatrixMadeFromClipPlanes() const
{
	const glm::mat4 Expected = glm::perspective(1.0f, 1.0f, NearPlane, FarPlane);
	return ProjectionMatrix[2][2] == Expected[2][2] && ProjectionMatrix[2][3] == Expected[2][3] && ProjectionMatrix[3][2] == Expected[3][2];
}

void FECameraComponent::UpdateFrustum()
{
	const glm::mat4 ProjectionRows = glm::transpose(ProjectionMatrix);
	const glm::mat4 PlaneFromViewToWorld = glm::transpose(ViewMatrix);

	glm::vec4 NearPlaneInViewSpace = ProjectionRows[3] + ProjectionRows[2];
	glm::vec4 FarPlaneInViewSpace = ProjectionRows[3] - ProjectionRows[2];

	if (IsProjectionMatrixMadeFromClipPlanes())
	{
		// Far distance is not accurate in the float projection matrix
		NearPlaneInViewSpace = glm::vec4(0.0f, 0.0f, -1.0f, -std::min(NearPlane, FarPlane));
		FarPlaneInViewSpace = glm::vec4(0.0f, 0.0f, 1.0f, std::max(NearPlane, FarPlane));
	}
	else if (glm::vec3(FarPlaneInViewSpace) == glm::vec3(0.0f))
	{
		// Projection without a far plane
		FarPlaneInViewSpace = glm::vec4(0.0f, 0.0f, 1.0f, std::numeric_limits<float>::max());
	}

	Frustum.LeftPlane.SetFromGeneralFormCoefficients(PlaneFromViewToWorld * (ProjectionRows[3] + ProjectionRows[0]));
	Frustum.RightPlane.SetFromGeneralFormCoefficients(PlaneFromViewToWorld * (ProjectionRows[3] - ProjectionRows[0]));
	Frustum.BottomPlane.SetFromGeneralFormCoefficients(PlaneFromViewToWorld * (ProjectionRows[3] + ProjectionRows[1]));
	Frustum.TopPlane.SetFromGeneralFormCoefficients(PlaneFromViewToWorld * (ProjectionRows[3] - ProjectionRows[1]));
	Frustum.NearPlane.SetFromGeneralFormCoefficients(PlaneFromViewToWorld * NearPlaneInViewSpace);
	Frustum.FarPlane.SetFromGeneralFormCoefficients(PlaneFromViewToWorld * FarPlaneInViewSpace);
}

FEFrustum FECameraComponent::GetFrustum()
{
	UpdateFrustum();
	return Frustum;
}

float FECameraComponent::GetRenderScale()
{
	return RenderScale;
}

int FECameraComponent::GetRenderTargetWidth() const
{
	if (Viewport == nullptr)
	{
		LOG.Add("FECameraComponent::GetRenderTargetWidth Viewport is nullptr.", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return RenderTargetWidth;
	}

	return static_cast<int>(Viewport->GetWidth() * RenderScale);
}

int FECameraComponent::GetRenderTargetHeight() const
{
	if (Viewport == nullptr)
	{
		LOG.Add("FECameraComponent::GetRenderTargetHeight Viewport is nullptr.", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return RenderTargetHeight;
	}

	return static_cast<int>(Viewport->GetHeight() * RenderScale);
}

bool FECameraComponent::TryToSetViewportSize(const int Width, const int Height)
{
	return TryToSetViewportSizeInternal(Width, Height);
}

bool FECameraComponent::TryToSetViewportSizeInternal(const int Width, const int Height)
{
	if (Width < 1 || Height < 1)
		return false;

	if (Viewport == nullptr)
	{
		LOG.Add("FECameraComponent::TryToSetViewportSizeInternal Viewport is nullptr.", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return false;
	}

	if (Viewport->GetType() == FE_VIEWPORT_VIRTUAL)
	{
		Viewport->SetWidth(Width);
		Viewport->SetHeight(Height);
		RenderScale = 1.0f;
		AspectRatio = static_cast<float>(Viewport->GetWidth()) / static_cast<float>(Viewport->GetHeight());

		return true;
	}
	else
	{
		// If the viewport is not virtual this function should fail.
		LOG.Add("FECameraComponent::TryToSetViewportSizeInternal Viewport is not virtual.", "FE_LOG_RENDERING", FE_LOG_WARNING);
		return false;
	}

	return false;
}

bool FECameraComponent::IsBloomEnabled()
{
	return bBloomEnabled;
}

void FECameraComponent::SetBloomEnabled(const bool NewValue)
{
	bBloomEnabled = NewValue;
}

float FECameraComponent::GetBloomThreshold()
{
	return BloomThreshold;
}

void FECameraComponent::SetBloomThreshold(float NewValue)
{
	BloomThreshold = NewValue;
}

float FECameraComponent::GetBloomSize()
{
	return BloomSize;
}

void FECameraComponent::SetBloomSize(float NewValue)
{
	BloomSize = NewValue;
}

bool FECameraComponent::IsTemporalJitterEnabled()
{
	return bTemporalJitterEnabled;
}

void FECameraComponent::SetTemporalJitterEnabled(const bool NewValue)
{
	bTemporalJitterEnabled = NewValue;
}

size_t FECameraComponent::GetTemporalJitterSequenceLength()
{
	return TemporalJitterSequenceLength;
}

void FECameraComponent::SetTemporalJitterSequenceLength(size_t NewValue)
{
	TemporalJitterSequenceLength = NewValue;
}

glm::vec2 FECameraComponent::GetTemporalJitterOffset()
{
	if (!bTemporalJitterEnabled)
		return glm::vec2(0.0f);

	return CurrentTemporalJitterOffset;
}

// Halton jitter
void FECameraComponent::UpdateTemporalJitterOffset()
{
	if (LastTemporalFrameIndexUpdateEngineFrame == ENGINE.GetCurrentFrameIndex())
		return;

	LastTemporalFrameIndexUpdateEngineFrame = ENGINE.GetCurrentFrameIndex();

	CurrentTemporalJitterOffset = glm::vec2(0.0f, 0.0f);
	TemporalFrameIndex = (TemporalFrameIndex + 1) % TemporalJitterSequenceLength;

	constexpr int BaseX = 2;
	int Index = TemporalFrameIndex + 1;
	float InvBase = 1.0f / BaseX;
	float Fraction = InvBase;
	while (Index > 0)
	{
		CurrentTemporalJitterOffset.x += (Index % BaseX) * Fraction;
		Index /= BaseX;
		Fraction *= InvBase;
	}

	constexpr int BaseY = 3;
	Index = TemporalFrameIndex + 1;
	InvBase = 1.0f / BaseY;
	Fraction = InvBase;
	while (Index > 0)
	{
		CurrentTemporalJitterOffset.y += (Index % BaseY) * Fraction;
		Index /= BaseY;
		Fraction *= InvBase;
	}

	CurrentTemporalJitterOffset.x -= 0.5f;
	CurrentTemporalJitterOffset.y -= 0.5f;
}

float FECameraComponent::GetFXAASpanMax()
{
	return FXAASpanMax;
}

void FECameraComponent::SetFXAASpanMax(float NewValue)
{
	FXAASpanMax = NewValue;
}

float FECameraComponent::GetFXAAReduceMin()
{
	return FXAAReduceMin;
}

void FECameraComponent::SetFXAAReduceMin(float NewValue)
{
	FXAAReduceMin = NewValue;
}

float FECameraComponent::GetFXAAReduceMul()
{
	return FXAAReduceMul;
}

void FECameraComponent::SetFXAAReduceMul(float NewValue)
{
	FXAAReduceMul = NewValue;
}

bool FECameraComponent::IsDOFEnabled()
{
	return bDOFEnabled;
}

void FECameraComponent::SetDOFEnabled(const bool NewValue)
{
	bDOFEnabled = NewValue;
}

float FECameraComponent::GetDOFNearDistance()
{
	return DOFNearDistance;
}

void FECameraComponent::SetDOFNearDistance(float NewValue)
{
	DOFNearDistance = NewValue;
}

float FECameraComponent::GetDOFFarDistance()
{
	return DOFFarDistance;
}

void FECameraComponent::SetDOFFarDistance(float NewValue)
{
	DOFFarDistance = NewValue;
}

float FECameraComponent::GetDOFStrength()
{
	return DOFStrength;
}

void FECameraComponent::SetDOFStrength(float NewValue)
{
	DOFStrength = NewValue;
}

float FECameraComponent::GetDOFDistanceDependentStrength()
{
	return DOFDistanceDependentStrength;
}

void FECameraComponent::SetDOFDistanceDependentStrength(float NewValue)
{
	DOFDistanceDependentStrength = NewValue;
}

bool FECameraComponent::IsChromaticAberrationEnabled()
{
	return bChromaticAberrationEnabled;
}

void FECameraComponent::SetChromaticAberrationEnabled(const bool NewValue)
{
	bChromaticAberrationEnabled = NewValue;
}

float FECameraComponent::GetChromaticAberrationIntensity()
{
	return ChromaticAberrationIntensity;
}

void FECameraComponent::SetChromaticAberrationIntensity(float NewValue)
{
	ChromaticAberrationIntensity = NewValue;
}

bool FECameraComponent::IsSSAOEnabled()
{
	return bSSAOActive;
}

void FECameraComponent::SetSSAOEnabled(const bool NewValue)
{
	bSSAOActive = NewValue;
}

int FECameraComponent::GetSSAOSampleCount()
{
	return SSAOSampleCount;
}

void FECameraComponent::SetSSAOSampleCount(int NewValue)
{
	if (NewValue < 1)
		NewValue = 1;

	if (NewValue > 64)
		NewValue = 64;

	SSAOSampleCount = NewValue;
}

bool FECameraComponent::IsSSAOSmallDetailsEnabled()
{
	return bSSAOSmallDetails;
}

void FECameraComponent::SetSSAOSmallDetailsEnabled(const bool NewValue)
{
	bSSAOSmallDetails = NewValue;
}

bool FECameraComponent::IsSSAOResultBlurred()
{
	return bSSAOBlurred;
}

void FECameraComponent::SetSSAOResultBlurred(const bool NewValue)
{
	bSSAOBlurred = NewValue;
}

float FECameraComponent::GetSSAOBias()
{
	return SSAOBias;
}

void FECameraComponent::SetSSAOBias(const float NewValue)
{
	SSAOBias = NewValue;
}

float FECameraComponent::GetSSAORadius()
{
	return SSAORadius;
}

void FECameraComponent::SetSSAORadius(const float NewValue)
{
	SSAORadius = NewValue;
}

float FECameraComponent::GetSSAORadiusSmallDetails()
{
	return SSAORadiusSmallDetails;
}

void FECameraComponent::SetSSAORadiusSmallDetails(const float NewValue)
{
	SSAORadiusSmallDetails = NewValue;
}

float FECameraComponent::GetSSAOSmallDetailsWeight()
{
	return SSAOSmallDetailsWeight;
}

void FECameraComponent::SetSSAOSmallDetailsWeight(const float NewValue)
{
	SSAOSmallDetailsWeight = NewValue;
}

bool FECameraComponent::IsDistanceFogEnabled()
{
	return bDistanceFogEnabled;
}

void FECameraComponent::SetDistanceFogEnabled(const bool NewValue)
{
	if (bDistanceFogEnabled == false && NewValue == true)
	{
		if (DistanceFogDensity <= 0.0f)
			DistanceFogDensity = 0.007f;
		if (DistanceFogGradient <= 0.0f)
			DistanceFogGradient = 2.5f;
	}
	bDistanceFogEnabled = NewValue;
}

float FECameraComponent::GetDistanceFogDensity()
{
	return DistanceFogDensity;
}

void FECameraComponent::SetDistanceFogDensity(const float NewValue)
{
	DistanceFogDensity = NewValue;
}

float FECameraComponent::GetDistanceFogGradient()
{
	return DistanceFogGradient;
}

void FECameraComponent::SetDistanceFogGradient(const float NewValue)
{
	DistanceFogGradient = NewValue;
}

const FEViewport* FECameraComponent::GetViewport()
{
	return Viewport;
}

FERenderingPipeline FECameraComponent::GetRenderingPipeline() const
{
	return RenderingPipeline;
}