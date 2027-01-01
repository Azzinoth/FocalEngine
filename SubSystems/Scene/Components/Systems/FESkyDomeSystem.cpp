#include "FESkyDomeSystem.h"
#include "FELightSystem.h"
using namespace FocalEngine;

#ifdef FOCAL_ENGINE_SHARED
extern "C" __declspec(dllexport) void* GetSkyDomeSystem()
{
	return FESkyDomeSystem::GetInstancePointer();
}
#endif

FESkyDomeSystem::FESkyDomeSystem()
{
	const std::string ShaderFolder = RESOURCE_MANAGER.EngineFolder + "CoreExtensions//StandardMaterial//SkyDome//";
	AtmosphereShader = RESOURCE_MANAGER.CreateShader("FESkyDome", RESOURCE_MANAGER.LoadGLSL(ShaderFolder + "FE_SkyDome_VS.glsl").c_str(),
																  RESOURCE_MANAGER.LoadGLSL(ShaderFolder + "FE_SkyDome_FS.glsl").c_str(),
																  nullptr, nullptr, nullptr, nullptr,
																  FEEngineResourceIDs::SkyDomeShader);
	RESOURCE_MANAGER.SetTagInternal(AtmosphereShader, ENGINE_RESOURCE_TAG);

	CubeTextureShader = RESOURCE_MANAGER.CreateShader("FESkyCubeTexture", RESOURCE_MANAGER.LoadGLSL(ShaderFolder + "FE_SkyDome_VS.glsl").c_str(),
																		  RESOURCE_MANAGER.LoadGLSL(ShaderFolder + "FE_SkyCubeTexture_FS.glsl").c_str(),
																		  nullptr, nullptr, nullptr, nullptr,
																		  FEEngineResourceIDs::SkyCubeTextureShader);
	RESOURCE_MANAGER.SetTagInternal(CubeTextureShader, ENGINE_RESOURCE_TAG);

	RegisterOnComponentCallbacks();
	COMPONENTS_TOOL.RegisterComponentToJsonFunction<FESkyDomeComponent>(SkyDomeComponentToJson);
	COMPONENTS_TOOL.RegisterComponentFromJsonFunction<FESkyDomeComponent>(SkyDomeComponentFromJson);
	COMPONENTS_TOOL.RegisterComponentDuplicateFunction<FESkyDomeComponent>(DuplicateSkyDomeComponent);
}

void FESkyDomeSystem::RegisterOnComponentCallbacks()
{
	SCENE_MANAGER.RegisterOnComponentDestroyCallback<FESkyDomeComponent>(OnMyComponentDestroy);
}

void FESkyDomeSystem::OnSceneClear()
{
	RegisterOnComponentCallbacks();
}

void FESkyDomeSystem::OnMyComponentDestroy(FEEntity* Entity, bool bIsSceneClearing)
{
	if (bIsSceneClearing)
		return;

	if (Entity == nullptr || !Entity->HasComponent<FEInstancedComponent>())
		return;
}

void FESkyDomeSystem::DuplicateSkyDomeComponent(FEEntity* SourceEntity, FEEntity* TargetEntity)
{
	if (SourceEntity == nullptr || TargetEntity == nullptr)
		return;

	if (!SourceEntity->HasComponent<FESkyDomeComponent>())
		return;

	// Only one sky dome in a scene is supported.
	if (SourceEntity->GetParentScene() != TargetEntity->GetParentScene())
		TargetEntity->AddComponent<FESkyDomeComponent>(SourceEntity->GetComponent<FESkyDomeComponent>());
}

FESkyDomeSystem::~FESkyDomeSystem() {};

bool FESkyDomeSystem::IsEnabled()
{
	return bEnabled;
}

void FESkyDomeSystem::SetEnabled(bool NewValue)
{
	bEnabled = NewValue;
}

Json::Value FESkyDomeSystem::SkyDomeComponentToJson(FEEntity* Entity)
{
	Json::Value Root;
	if (Entity == nullptr || !Entity->HasComponent<FESkyDomeComponent>())
	{
		LOG.Add("FESkyDomeSystem::SkyDomeComponentToJson Entity is nullptr or does not have FESkyDomeComponent", "FE_LOG_ECS", FE_LOG_WARNING);
		return Root;
	}
	FESkyDomeComponent& SkyDomeComponent = Entity->GetComponent<FESkyDomeComponent>();

	Root["Enabled"] = SKY_DOME_SYSTEM.bEnabled;
	Root["SkyType"] = static_cast<int>(SkyDomeComponent.GetSkyType());
	Root["CubeTextureID"] = SkyDomeComponent.GetCubeTexture() == nullptr ? "none" : UNIQUE_ID.ToString(SkyDomeComponent.GetCubeTexture()->GetID());
	Root["Rotation"] = SkyDomeComponent.GetRotation();
	Root["Brightness"] = SkyDomeComponent.GetBrightness();
	Root["Tint"]["R"] = SkyDomeComponent.GetTint().x;
	Root["Tint"]["G"] = SkyDomeComponent.GetTint().y;
	Root["Tint"]["B"] = SkyDomeComponent.GetTint().z;

	return Root;
}

void FESkyDomeSystem::SkyDomeComponentFromJson(FEEntity* Entity, const Json::Value& Root)
{
	if (Entity == nullptr)
	{
		LOG.Add("FESkyDomeSystem::SkyDomeComponentFromJson Entity is nullptr", "FE_LOG_ECS", FE_LOG_WARNING);
		return;
	}

	Entity->AddComponent<FESkyDomeComponent>();
	FESkyDomeComponent& SkyDomeComponent = Entity->GetComponent<FESkyDomeComponent>();
	// In old scenes sky was a hidden game model and always atmosphere.
	if (!Root.isMember("SkyType"))
	{
		if (Entity->HasComponent<FEGameModelComponent>())
			Entity->RemoveComponent<FEGameModelComponent>();
		Entity->SetComponentVisible(ComponentVisibilityType::GAME_MODEL, true);
		return;
	}

	SkyDomeComponent.SetSkyType(static_cast<FESkyType>(Root["SkyType"].asInt()));
	if (Root["CubeTextureID"].asString() != "none")
		SkyDomeComponent.SetCubeTexture(RESOURCE_MANAGER.GetTexture(UNIQUE_ID.FromString(Root["CubeTextureID"].asString())));

	SkyDomeComponent.SetRotation(Root["Rotation"].asFloat());
	SkyDomeComponent.SetBrightness(Root["Brightness"].asFloat());
	SkyDomeComponent.SetTint(glm::vec3(Root["Tint"]["R"].asFloat(), Root["Tint"]["G"].asFloat(), Root["Tint"]["B"].asFloat()));
}

FEEntity* FESkyDomeSystem::GetSun(FEScene* Scene)
{
	FEEntity* Result = nullptr;
	// Renderer also uses the last one.
	for (FEEntity* LightEntity : Scene->GetEntityListWithComponent<FELightComponent>())
	{
		FELightComponent& LightComponent = LightEntity->GetComponent<FELightComponent>();
		if (LightComponent.GetType() == FE_DIRECTIONAL_LIGHT && LightComponent.IsLightEnabled())
			Result = LightEntity;
	}

	return Result;
}

void FESkyDomeSystem::Render(FEScene* Scene, const FESkyDomeComponent& SkyDomeComponent, const glm::mat4& ViewMatrix, const glm::mat4& ProjectionMatrix, const bool bFinalColors)
{
	FEShader* Shader = AtmosphereShader;
	// Texture is not a cube while its file is still loading.
	FETexture* CubeTexture = SkyDomeComponent.GetCubeTexture();
	if (SkyDomeComponent.GetSkyType() == FESkyType::CubeTexture && CubeTexture != nullptr && CubeTexture->GetType() == FE_TEXTURE_TYPE::FE_TEXTURE_CUBE)
	{
		Shader = CubeTextureShader;
		CubeTexture->Bind(0);
		Shader->UpdateUniformData("SkyRotation", SkyDomeComponent.GetRotation());
	}
	else
	{
		FEEntity* Sun = GetSun(Scene);
		Shader->UpdateUniformData("SunDirection", Sun == nullptr ? glm::vec3(0.0f, -1.0f, 0.0f) : LIGHT_SYSTEM.GetDirection(Sun));
		Shader->UpdateUniformData("SunIntensity", Sun == nullptr ? 0.0f : Sun->GetComponent<FELightComponent>().GetColor().x * Sun->GetComponent<FELightComponent>().GetIntensity());
	}

	Shader->UpdateUniformData("FEViewMatrix", ViewMatrix);
	Shader->UpdateUniformData("FEProjectionMatrix", ProjectionMatrix);
	Shader->UpdateUniformData("SkyColor", SkyDomeComponent.GetTint() * SkyDomeComponent.GetBrightness());
	Shader->UpdateUniformData("FinalColors", bFinalColors ? 1.0f : 0.0f);
	Shader->Start();
	Shader->LoadUniformsDataToGPU();

	// Depth of the sky is the same as of the cleared depth buffer.
	FE_GL_ERROR(glDepthFunc(GL_LEQUAL));
	// Without it borders between sides of a cube texture are visible.
	const bool bSeamlessCubeTextures = glIsEnabled(GL_TEXTURE_CUBE_MAP_SEAMLESS) == GL_TRUE;
	FE_GL_ERROR(glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS));

	FEMesh* Sphere = RESOURCE_MANAGER.GetMesh(FEEngineResourceIDs::SphereMesh);
	FE_GL_ERROR(glBindVertexArray(Sphere->GetVaoID()));
	FE_GL_ERROR(glEnableVertexAttribArray(0));
	FE_GL_ERROR(glDrawElements(GL_TRIANGLES, Sphere->GetVertexCount(), GL_UNSIGNED_INT, nullptr));
	FE_GL_ERROR(glDisableVertexAttribArray(0));
	FE_GL_ERROR(glBindVertexArray(0));

	if (!bSeamlessCubeTextures)
		FE_GL_ERROR(glDisable(GL_TEXTURE_CUBE_MAP_SEAMLESS));
	FE_GL_ERROR(glDepthFunc(GL_LESS));
	Shader->Stop();
	if (Shader == CubeTextureShader)
		CubeTexture->UnBind();
}