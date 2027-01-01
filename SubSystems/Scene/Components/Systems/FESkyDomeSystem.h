#pragma once
#include "../../Scene/FESceneManager.h"

namespace FocalEngine
{
	class FOCAL_ENGINE_API FESkyDomeSystem
	{
		friend class FEScene;
		friend class FERenderer;
		friend class FEngine;
		
		SINGLETON_PRIVATE_PART(FESkyDomeSystem)

		static void OnMyComponentDestroy(FEEntity* Entity, bool bIsSceneClearing);
		void RegisterOnComponentCallbacks();
		void OnSceneClear();

		static void DuplicateSkyDomeComponent(FEEntity* SourceEntity, FEEntity* TargetEntity);

		FEShader* AtmosphereShader = nullptr;
		FEShader* CubeTextureShader = nullptr;
		bool bEnabled = true;

		static Json::Value SkyDomeComponentToJson(FEEntity* Entity);
		static void SkyDomeComponentFromJson(FEEntity* Entity, const Json::Value& Root);
	public:
		SINGLETON_PUBLIC_PART(FESkyDomeSystem)

		bool IsEnabled();
		void SetEnabled(bool NewValue);

		// Directional light that colors the atmosphere, nullptr if the scene has none.
		FEEntity* GetSun(FEScene* Scene);
		// Final colors are for pictures in UI, without them colors are for the post processing of a camera.
		void Render(FEScene* Scene, const FESkyDomeComponent& SkyDomeComponent, const glm::mat4& ViewMatrix, const glm::mat4& ProjectionMatrix, bool bFinalColors = false);
	};

#ifdef FOCAL_ENGINE_SHARED
	extern "C" __declspec(dllexport) void* GetSkyDomeSystem();
	#define SKY_DOME_SYSTEM (*static_cast<FESkyDomeSystem*>(GetSkyDomeSystem()))
#else
	#define SKY_DOME_SYSTEM FESkyDomeSystem::GetInstance()
#endif
}