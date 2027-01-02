#pragma once
#include "../../Scene/FESceneManager.h"

namespace FocalEngine
{
	class FOCAL_ENGINE_API FEReflectionProbeSystem
	{
		friend class FEngine;
		friend class FERenderer;

		SINGLETON_PRIVATE_PART(FEReflectionProbeSystem)

		static void OnMyComponentDestroy(FEEntity* Entity, bool bIsSceneClearing);

		static void DuplicateReflectionProbeComponent(FEEntity* SourceEntity, FEEntity* TargetEntity);

		static Json::Value ReflectionProbeComponentToJson(FEEntity* Entity);
		static void ReflectionProbeComponentFromJson(FEEntity* Entity, const Json::Value& Root);
	public:
		SINGLETON_PUBLIC_PART(FEReflectionProbeSystem)
	};

#ifdef FOCAL_ENGINE_SHARED
	extern "C" __declspec(dllexport) void* GetReflectionProbeSystem();
	#define REFLECTION_PROBE_SYSTEM (*static_cast<FEReflectionProbeSystem*>(GetReflectionProbeSystem()))
#else
	#define REFLECTION_PROBE_SYSTEM FEReflectionProbeSystem::GetInstance()
#endif
}