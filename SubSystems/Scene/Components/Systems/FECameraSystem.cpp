#include "FECameraSystem.h"
#include "../FEngine.h"
using namespace FocalEngine;

#ifdef FOCAL_ENGINE_SHARED
extern "C" __declspec(dllexport) void* GetCameraSystem()
{
	return FECameraSystem::GetInstancePointer();
}
#endif

FECameraSystem::FECameraSystem()
{
	RegisterOnComponentCallbacks();
	ENGINE.AddOnViewportResizeCallback(OnViewportResize);

	COMPONENTS_TOOL.RegisterComponentToJsonFunction<FECameraComponent>(CameraComponentToJson);
	COMPONENTS_TOOL.RegisterComponentFromJsonFunction<FECameraComponent>(CameraComponentFromJson);
	COMPONENTS_TOOL.RegisterComponentDuplicateFunction<FECameraComponent>(DuplicateCameraComponent);
}

void FECameraSystem::RegisterOnComponentCallbacks()
{
	SCENE_MANAGER.RegisterOnComponentConstructCallback<FECameraComponent>(OnMyComponentAdded);
	SCENE_MANAGER.RegisterOnComponentDestroyCallback<FECameraComponent>(OnMyComponentDestroy);
}

void FECameraSystem::OnMyComponentAdded(FEEntity* Entity)
{
	if (Entity == nullptr || !Entity->HasComponent<FECameraComponent>())
		return;

	FECameraComponent& CameraComponent = Entity->GetComponent<FECameraComponent>();
}

void FECameraSystem::DuplicateCameraComponent(FEEntity* SourceEntity, FEEntity* TargetEntity)
{
	if (SourceEntity == nullptr || TargetEntity == nullptr || !SourceEntity->HasComponent<FECameraComponent>())
		return;

	FECameraComponent& OriginalCameraComponent = SourceEntity->GetComponent<FECameraComponent>();
	TargetEntity->AddComponent<FECameraComponent>();

	FECameraComponent& NewCameraComponent = TargetEntity->GetComponent<FECameraComponent>();
	FEViewport* FreshViewport = NewCameraComponent.Viewport;
	NewCameraComponent = OriginalCameraComponent;
	NewCameraComponent.Viewport = FreshViewport;
	// By default, duplicated camera component should not be a main camera.
	NewCameraComponent.bIsMainCamera = false;
	// But if component is duplicated as part of scene duplication, it could be a main camera.
	// If no other camera is set as main camera in parent scene, it will be set as main camera.
	if (CAMERA_SYSTEM.GetMainCamera(TargetEntity->GetParentScene()) == nullptr)
		NewCameraComponent.bIsMainCamera = true;
}

void FECameraSystem::OnMyComponentDestroy(FEEntity* Entity, bool bIsSceneClearing)
{
	if (Entity == nullptr || !Entity->HasComponent<FECameraComponent>())
		return;

	FECameraComponent& CameraComponent = Entity->GetComponent<FECameraComponent>();

	auto DataIterator = RENDERER.CameraRenderingDataMap.begin();
	while (DataIterator != RENDERER.CameraRenderingDataMap.end())
	{
		if (DataIterator->second == nullptr)
		{
			DataIterator++;
			continue;
		}

		if (DataIterator->second->CameraEntity == Entity)
		{
			delete DataIterator->second;
			RENDERER.CameraRenderingDataMap.erase(DataIterator);
			break;
		}
		
		DataIterator++;
	}

	auto ViewPortIterator = CAMERA_SYSTEM.ViewPortToCameraEntities.begin();
	while (ViewPortIterator != CAMERA_SYSTEM.ViewPortToCameraEntities.end())
	{
		for (size_t i = 0; i < ViewPortIterator->second.size(); i++)
		{
			if (ViewPortIterator->second[i] == Entity)
			{
				ViewPortIterator->second.erase(ViewPortIterator->second.begin() + i);
				break;
			}
		}

		ViewPortIterator++;
	}
}

FECameraSystem::~FECameraSystem() {};

void FECameraSystem::SetMainCamera(FEEntity* CameraEntity)
{
	if (CameraEntity == nullptr || !CameraEntity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::SetMainCamera CameraEntity is nullptr or does not have a camera component.", "FE_LOG_ECS", FE_LOG_ERROR);
		return;
	}

	if (CameraEntity->GetParentScene() == nullptr)
	{
		LOG.Add("FECameraSystem::SetMainCamera CameraEntity does not have a parent scene.", "FE_LOG_ECS", FE_LOG_ERROR);
		return;
	}

	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();

	std::vector<FEUUID> EntitiesWithCameraComponent = CameraEntity->GetParentScene()->GetEntityIDListWithComponent<FECameraComponent>();
	// Loop through all camera components and set them to not be the main camera.
	for (const FEUUID& EntityID : EntitiesWithCameraComponent)
	{
		FEEntity* Entity = CameraEntity->GetParentScene()->GetEntity(EntityID);
		if (Entity == nullptr || !Entity->HasComponent<FECameraComponent>())
			continue;

		FECameraComponent& OtherCameraComponent = Entity->GetComponent<FECameraComponent>();
		OtherCameraComponent.bIsMainCamera = false;
	}

	CameraComponent.bIsMainCamera = true;
}

FEEntity* FECameraSystem::GetMainCamera(FEScene* Scene) const
{
	if (Scene == nullptr)
	{
		LOG.Add("FECameraSystem::GetMainCamera Scene is nullptr.", "FE_LOG_ECS", FE_LOG_ERROR);
		return nullptr;
	}

	std::vector<FEUUID> EntitiesWithCameraComponent = Scene->GetEntityIDListWithComponent<FECameraComponent>();
	for (const FEUUID& EntityID : EntitiesWithCameraComponent)
	{
		FEEntity* Entity = Scene->GetEntity(EntityID);
		if (Entity == nullptr || !Entity->HasComponent<FECameraComponent>())
			continue;

		FECameraComponent& CameraComponent = Entity->GetComponent<FECameraComponent>();
		if (CameraComponent.bIsMainCamera)
			return Entity;
	}

	return nullptr;
}

void FECameraSystem::OnViewportResize(FEUUID ViewportID)
{
	if (UNIQUE_ID.IsNull(ViewportID))
	{
		LOG.Add("FECameraSystem::OnViewportResize ViewportID is null.", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return;
	}

	// Check if we are managing cameras for this viewport.
	if (CAMERA_SYSTEM.ViewPortToCameraEntities.find(ViewportID) == CAMERA_SYSTEM.ViewPortToCameraEntities.end())
		return;

	std::vector<FEEntity*> CameraEntities = CAMERA_SYSTEM.ViewPortToCameraEntities[ViewportID];
	for (FEEntity* CameraEntity : CameraEntities)
	{
		if (CameraEntity == nullptr || !CameraEntity->HasComponent<FECameraComponent>())
			continue;

		FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();
		if (CameraComponent.Viewport->Width <= 0 || CameraComponent.Viewport->Height <= 0)
			break;
		
		CameraComponent.AspectRatio = static_cast<float>(CameraComponent.Viewport->GetWidth()) / static_cast<float>(CameraComponent.Viewport->GetHeight());
		RENDERER.ForceCameraRenderingDataUpdate(CameraEntity);
	}
}

bool FECameraSystem::SetCameraRenderScale(FEEntity* CameraEntity, float NewValue)
{
	if (CameraEntity == nullptr || !CameraEntity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::SetCameraRenderScale CameraEntity is nullptr or does not have a camera component.", "FE_LOG_RENDERING", FE_LOG_ERROR);
		return false;
	}

	if (NewValue <= 0.0f)
	{
		LOG.Add("FECameraSystem::SetCameraRenderScale Render scale is less than or equal to zero.", "FE_LOG_RENDERING", FE_LOG_WARNING);
		return false;
	}

	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();
	// If render scale is not changed, we do not need to update anything.
	if (abs(CameraComponent.RenderScale - NewValue) < 0.0001f)
		return false;

	CameraComponent.RenderScale = NewValue;
	RENDERER.ForceCameraRenderingDataUpdate(CameraEntity);

	return true;
}

void FECameraSystem::Update(const double DeltaTime)
{
	std::vector<FEScene*> ActiveScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::Active | FESceneFlag::Renderable);
	for (FEScene* Scene : ActiveScenes)
	{
		std::vector<FEUUID> EntitiesWithCameraComponent = Scene->GetEntityIDListWithComponent<FECameraComponent>();
		for (const FEUUID& EntityID : EntitiesWithCameraComponent)
		{
			FEEntity* Entity = Scene->GetEntity(EntityID);
			if (Entity == nullptr || !Entity->HasComponent<FECameraComponent>())
				continue;

			IndividualUpdate(Entity, DeltaTime);
		}
	}
}

void FECameraSystem::IndividualUpdate(FEEntity* CameraEntity, const double DeltaTime)
{
	if (CameraEntity == nullptr || !CameraEntity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::IndividualUpdate CameraEntity is nullptr or does not have a camera component.", "FE_LOG_ECS", FE_LOG_ERROR);
		return;
	}

	FETransformComponent& TransformComponent = CameraEntity->GetComponent<FETransformComponent>();
	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();

	// Saved before view matrix is updated, otherwise camera without script would have no motion. Script updates view matrix later in the frame.
	CameraComponent.PreviousFrameViewMatrix = CameraComponent.ViewMatrix;

	// If no script is attached, we will use default camera view matrix update.
	if (!CameraEntity->HasComponent<FENativeScriptComponent>())
		CameraComponent.ViewMatrix = glm::inverse(TransformComponent.GetWorldMatrix());

	CameraComponent.ProjectionMatrix = glm::perspective(glm::radians(CameraComponent.FOV), CameraComponent.AspectRatio, CameraComponent.NearPlane, CameraComponent.FarPlane);
	
	if (CameraComponent.IsTemporalJitterEnabled())
	{
		CameraComponent.UpdateTemporalJitterOffset();

		glm::mat4 JitterMatrix = glm::translate(glm::mat4(1.0f),
												glm::vec3(2.0f * CameraComponent.GetTemporalJitterOffset().x / CameraComponent.GetRenderTargetWidth(),
												          -2.0f * CameraComponent.GetTemporalJitterOffset().y / CameraComponent.GetRenderTargetHeight(), 0.0f));
		CameraComponent.ProjectionMatrix = JitterMatrix * CameraComponent.ProjectionMatrix;
	}
}

bool FECameraSystem::SetCameraViewport(FEEntity* CameraEntity, FEUUID ViewportID)
{
	if (CameraEntity == nullptr || !CameraEntity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::SetCameraViewport CameraEntity is nullptr or does not have a camera component.", "FE_LOG_ECS", FE_LOG_ERROR);
		return false;
	}

	if (UNIQUE_ID.IsNull(ViewportID))
	{
		LOG.Add("FECameraSystem::SetCameraViewport ViewportID is null.", "FE_LOG_ECS", FE_LOG_ERROR);
		return false;
	}

	FEViewport* Viewport = ENGINE.GetViewport(ViewportID);
	if (Viewport == nullptr)
	{
		LOG.Add("FECameraSystem::SetCameraViewport Viewport was not found with such ViewportID.", "FE_LOG_ECS", FE_LOG_ERROR);
		return false;
	}

	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();
	if (CameraComponent.Viewport != nullptr)
		delete CameraComponent.Viewport;
	CameraComponent.Viewport = Viewport;

	ViewPortToCameraEntities[Viewport->ID].push_back(CameraEntity);

	// Viewport that was used before already has its size, no resize will come for it.
	if (Viewport->Width > 0 && Viewport->Height > 0)
	{
		CameraComponent.AspectRatio = static_cast<float>(Viewport->GetWidth()) / static_cast<float>(Viewport->GetHeight());
		RENDERER.ForceCameraRenderingDataUpdate(CameraEntity);
	}

	IndividualUpdate(CameraEntity, 0.0);
	return true;
}

FEViewport* FECameraSystem::GetMainCameraViewport(FEScene* Scene) const
{
	if (Scene == nullptr)
	{
		LOG.Add("FECameraSystem::GetMainCameraViewport Scene is nullptr.", "FE_LOG_ECS", FE_LOG_ERROR);
		return nullptr;
	}

	std::vector<FEUUID> EntitiesWithCameraComponent = Scene->GetEntityIDListWithComponent<FECameraComponent>();
	for (const FEUUID& EntityID : EntitiesWithCameraComponent)
	{
		FEEntity* Entity = Scene->GetEntity(EntityID);
		if (Entity == nullptr || !Entity->HasComponent<FECameraComponent>())
			continue;

		FECameraComponent& CameraComponent = Entity->GetComponent<FECameraComponent>();
		if (CameraComponent.bIsMainCamera)
			return CameraComponent.Viewport;
	}

	return nullptr;
}

Json::Value FECameraSystem::CameraComponentToJson(FEEntity* Entity)
{
	Json::Value Root;
	if (Entity == nullptr || !Entity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::CameraComponentToJson Entity is nullptr or does not have FECameraComponent", "FE_LOG_ECS", FE_LOG_WARNING);
		return Root;
	}
	FECameraComponent& CameraComponent = Entity->GetComponent<FECameraComponent>();

	Root["bIsMainCamera"] = CameraComponent.bIsMainCamera;

	Root["ClearColor"]["R"] = CameraComponent.ClearColor.x;
	Root["ClearColor"]["G"] = CameraComponent.ClearColor.y;
	Root["ClearColor"]["B"] = CameraComponent.ClearColor.z;
	Root["ClearColor"]["A"] = CameraComponent.ClearColor.w;

	Root["FOV"] = CameraComponent.FOV;
	Root["NearPlane"] = CameraComponent.NearPlane;
	Root["FarPlane"] = CameraComponent.FarPlane;
	Root["AspectRatio"] = CameraComponent.AspectRatio;
	Root["RenderingScale"] = CameraComponent.RenderScale;

	// *********** Gamma Correction & Exposure ***********
	Root["Gamma Correction & Exposure"]["Gamma"] = CameraComponent.GetGamma();
	Root["Gamma Correction & Exposure"]["Exposure"] = CameraComponent.GetExposure();
	// *********** Anti-Aliasing(FXAA) ***********
	Root["Anti-Aliasing(FXAA)"]["FXAASpanMax"] = CameraComponent.GetFXAASpanMax();
	Root["Anti-Aliasing(FXAA)"]["FXAAReduceMin"] = CameraComponent.GetFXAAReduceMin();
	Root["Anti-Aliasing(FXAA)"]["FXAAReduceMul"] = CameraComponent.GetFXAAReduceMul();
	// *********** Bloom ***********
	Root["Bloom"]["bIsBloom Enabled"] = CameraComponent.IsBloomEnabled();
	Root["Bloom"]["Threshold Brightness"] = CameraComponent.GetBloomThreshold();
	Root["Bloom"]["Bloom Size"] = CameraComponent.GetBloomSize();
	// *********** Depth of Field ***********
	Root["Depth of Field"]["bIsDepthOfField Enabled"] = CameraComponent.IsDOFEnabled();
	Root["Depth of Field"]["Near distance"] = CameraComponent.GetDOFNearDistance();
	Root["Depth of Field"]["Far distance"] = CameraComponent.GetDOFFarDistance();
	Root["Depth of Field"]["Strength"] = CameraComponent.GetDOFStrength();
	Root["Depth of Field"]["Distance dependent strength"] = CameraComponent.GetDOFDistanceDependentStrength();
	// *********** Distance fog ***********
	Root["Distance fog"]["isDistanceFog Enabled"] = CameraComponent.IsDistanceFogEnabled();
	Root["Distance fog"]["Density"] = CameraComponent.GetDistanceFogDensity();
	Root["Distance fog"]["Gradient"] = CameraComponent.GetDistanceFogGradient();
	// *********** Chromatic Aberration ***********
	Root["Chromatic Aberration"]["bIsChromaticAberration Enabled"] = CameraComponent.IsChromaticAberrationEnabled();
	Root["Chromatic Aberration"]["Shift strength"] = CameraComponent.GetChromaticAberrationIntensity();
	// *********** SSAO ***********
	Root["SSAO"]["isSSAO Active"] = CameraComponent.IsSSAOEnabled();
	Root["SSAO"]["Sample Count"] = CameraComponent.GetSSAOSampleCount();

	Root["SSAO"]["Small Details"] = CameraComponent.IsSSAOSmallDetailsEnabled();
	Root["SSAO"]["Blured"] = CameraComponent.IsSSAOResultBlurred();

	Root["SSAO"]["Bias"] = CameraComponent.GetSSAOBias();
	Root["SSAO"]["Radius"] = CameraComponent.GetSSAORadius();
	Root["SSAO"]["Radius Small Details"] = CameraComponent.GetSSAORadiusSmallDetails();
	Root["SSAO"]["Small Details Weight"] = CameraComponent.GetSSAOSmallDetailsWeight();

	return Root;
}

void FECameraSystem::CameraComponentFromJson(FEEntity* Entity, const Json::Value& Root)
{
	if (Entity == nullptr)
	{
		LOG.Add("FECameraSystem::CameraComponentFromJson Entity is nullptr", "FE_LOG_ECS", FE_LOG_WARNING);
		return;
	}

	Entity->AddComponent<FECameraComponent>();
	FECameraComponent& CameraComponent = Entity->GetComponent<FECameraComponent>();

	CameraComponent.bIsMainCamera = Root["bIsMainCamera"].asBool();

	CameraComponent.ClearColor.x = Root["ClearColor"]["R"].asFloat();
	CameraComponent.ClearColor.y = Root["ClearColor"]["G"].asFloat();
	CameraComponent.ClearColor.z = Root["ClearColor"]["B"].asFloat();
	CameraComponent.ClearColor.w = Root["ClearColor"]["A"].asFloat();

	CameraComponent.FOV = Root["FOV"].asFloat();
	CameraComponent.NearPlane = Root["NearPlane"].asFloat();
	CameraComponent.FarPlane = Root["FarPlane"].asFloat();
	CameraComponent.AspectRatio = Root["AspectRatio"].asFloat();
	if (Root.isMember("RenderingScale"))
		CameraComponent.RenderScale = Root["RenderingScale"].asFloat();

	// *********** Gamma Correction & Exposure ***********
	CameraComponent.SetGamma(Root["Gamma Correction & Exposure"]["Gamma"].asFloat());
	CameraComponent.SetExposure(Root["Gamma Correction & Exposure"]["Exposure"].asFloat());
	// *********** Anti-Aliasing(FXAA) ***********
	CameraComponent.SetFXAASpanMax(Root["Anti-Aliasing(FXAA)"]["FXAASpanMax"].asFloat());
	CameraComponent.SetFXAAReduceMin(Root["Anti-Aliasing(FXAA)"]["FXAAReduceMin"].asFloat());
	CameraComponent.SetFXAAReduceMul(Root["Anti-Aliasing(FXAA)"]["FXAAReduceMul"].asFloat());
	// *********** Bloom ***********
	if (Root["Bloom"].isMember("bIsBloom Enabled"))
		CameraComponent.SetBloomEnabled(Root["Bloom"]["bIsBloom Enabled"].asBool());

	CameraComponent.SetBloomThreshold(Root["Bloom"]["Threshold Brightness"].asFloat());
	CameraComponent.SetBloomSize(Root["Bloom"]["Bloom Size"].asFloat());
	// *********** Depth of Field ***********
	CameraComponent.SetDOFNearDistance(Root["Depth of Field"]["Near distance"].asFloat());
	CameraComponent.SetDOFFarDistance(Root["Depth of Field"]["Far distance"].asFloat());
	CameraComponent.SetDOFStrength(Root["Depth of Field"]["Strength"].asFloat());
	CameraComponent.SetDOFDistanceDependentStrength(Root["Depth of Field"]["Distance dependent strength"].asFloat());
	if (Root["Depth of Field"].isMember("bIsDepthOfField Enabled"))
		CameraComponent.SetDOFEnabled(Root["Depth of Field"]["bIsDepthOfField Enabled"].asBool());
	// *********** Distance fog ***********
	CameraComponent.SetDistanceFogEnabled(Root["Distance fog"]["isDistanceFog Enabled"].asBool());
	CameraComponent.SetDistanceFogDensity(Root["Distance fog"]["Density"].asFloat());
	CameraComponent.SetDistanceFogGradient(Root["Distance fog"]["Gradient"].asFloat());
	// *********** Chromatic Aberration ***********
	if (Root["Chromatic Aberration"].isMember("bIsChromaticAberration Enabled"))
		CameraComponent.SetChromaticAberrationEnabled(Root["Chromatic Aberration"]["bIsChromaticAberration Enabled"].asBool());

	CameraComponent.SetChromaticAberrationIntensity(Root["Chromatic Aberration"]["Shift strength"].asFloat());
	// *********** SSAO ***********
	CameraComponent.SetSSAOEnabled(Root["SSAO"]["isSSAO Active"].asBool());
	CameraComponent.SetSSAOSampleCount(Root["SSAO"]["Sample Count"].asInt());

	CameraComponent.SetSSAOSmallDetailsEnabled(Root["SSAO"]["Small Details"].asBool());
	CameraComponent.SetSSAOResultBlurred(Root["SSAO"]["Blured"].asBool());

	CameraComponent.SetSSAOBias(Root["SSAO"]["Bias"].asFloat());
	CameraComponent.SetSSAORadius(Root["SSAO"]["Radius"].asFloat());

	CameraComponent.SetSSAORadiusSmallDetails(Root["SSAO"]["Radius Small Details"].asFloat());
	CameraComponent.SetSSAOSmallDetailsWeight(Root["SSAO"]["Small Details Weight"].asFloat());
}

bool FECameraSystem::SetCameraRenderingPipeline(FEEntity* CameraEntity, FERenderingPipeline NewPipeline)
{
	if (CameraEntity == nullptr || !CameraEntity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::SetCameraRenderingPipeline CameraEntity is nullptr or does not have a camera component.", "FE_LOG_ECS", FE_LOG_ERROR);
		return false;
	}

	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();
	CameraComponent.RenderingPipeline = NewPipeline;
	RENDERER.ForceCameraRenderingDataUpdate(CameraEntity);

	return true;
}

void FECameraSystem::PointCameraAt(FEEntity* CameraEntity, glm::vec3 Target, glm::vec3 Up)
{
	if (CameraEntity == nullptr || !CameraEntity->HasComponent<FETransformComponent>() || !CameraEntity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::PointCameraAt CameraEntity is nullptr or does not have a transform or camera component.", "FE_LOG_ECS", FE_LOG_ERROR);
		return;
	}

	FETransformComponent& TransformComponent = CameraEntity->GetComponent<FETransformComponent>();
	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();

	glm::mat4 NewViewMatrix = glm::mat4(1.0f);

	glm::dvec3 CurrentPosition = TransformComponent.GetPosition(FE_WORLD_SPACE);
	// Camera that is already at the target keeps looking forward.
	if (CurrentPosition != glm::dvec3(0.0))
		NewViewMatrix = glm::lookAt(CurrentPosition, glm::dvec3(0.0f), glm::dvec3(0, 1, 0));

	NewViewMatrix = glm::translate(NewViewMatrix, -Target);
	CurrentPosition += Target;

	glm::dvec3 Position;
	glm::dquat Rotation;
	glm::dvec3 Scale;
	GEOMETRY.DecomposeMatrixToTranslationRotationScale(NewViewMatrix, Position, Rotation, Scale);

	// We need to update TransformComponent position and rotation.
	TransformComponent.SetPosition(CurrentPosition);
	TransformComponent.SetQuaternion(Rotation);
	TransformComponent.ForceSetWorldMatrix(TransformComponent.GetLocalMatrix());

	CameraComponent.SetViewMatrix(NewViewMatrix);
}

glm::dvec3 FECameraSystem::GetMouseRayToWorld(FEEntity* CameraEntity) const
{
	glm::dvec3 Result = glm::dvec3(0.0);

	if (CameraEntity == nullptr || !CameraEntity->HasComponent<FECameraComponent>())
	{
		LOG.Add("FECameraSystem::GetMouseRayToWorld CameraEntity is nullptr or does not have a camera component.", "FE_LOG_ECS", FE_LOG_ERROR);
		return Result;
	}

	FEScene* CameraScene = CameraEntity->GetParentScene();
	if (CameraScene == nullptr)
	{
		LOG.Add("FECameraSystem::GetMouseRayToWorld CameraEntity does not have a parent scene.", "FE_LOG_ECS", FE_LOG_ERROR);
		return Result;
	}

	FECameraComponent& CameraComponent = CameraEntity->GetComponent<FECameraComponent>();
	FEViewport* CameraViewport = CAMERA_SYSTEM.GetMainCameraViewport(CameraScene);
	if (CameraViewport == nullptr)
	{
		LOG.Add("FECameraSystem::GetMouseRayToWorld CurrentViewport is nullptr.", "FE_LOG_ECS", FE_LOG_ERROR);
		return Result;
	}

	glm::ivec2 ViewportPosition = glm::ivec2(CameraViewport->GetX(), CameraViewport->GetY());
	glm::ivec2 ViewportSize = glm::ivec2(CameraViewport->GetWidth(), CameraViewport->GetHeight());

	Result = GEOMETRY.CreateMouseRayToWorld(INPUT.GetMouseX(), INPUT.GetMouseY(),
											CameraComponent.GetViewMatrix(), CameraComponent.GetProjectionMatrix(),
											ViewportPosition, ViewportSize);

	return Result;
}