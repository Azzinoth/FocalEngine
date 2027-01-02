#include "FENativeScriptSystem.h"
#ifndef FOCAL_ENGINE_SHARED
#include "FENativeScriptConnector.h"
#endif
using namespace FocalEngine;

#ifdef FOCAL_ENGINE_SHARED
extern "C" __declspec(dllexport) void* GetNativeScriptSystem()
{
	return FENativeScriptSystem::GetInstancePointer();
}
#endif

FENativeScriptSystem::FENativeScriptSystem()
{
	RegisterOnComponentCallbacks();
	COMPONENTS_TOOL.RegisterComponentToJsonFunction<FENativeScriptComponent>(NativeScriptComponentToJson);
	COMPONENTS_TOOL.RegisterComponentFromJsonFunction<FENativeScriptComponent>(NativeScriptComponentFromJson);
	COMPONENTS_TOOL.RegisterComponentDuplicateFunction<FENativeScriptComponent>(DuplicateNativeScriptComponent);

	// We should clean folder with extracted native scripts.
	std::string ExtractedFolderPath = FILE_SYSTEM.GetCurrentWorkingPath() + "/ExtractedNativeScripts/";
	if (FILE_SYSTEM.DoesDirectoryExist(ExtractedFolderPath))
		FILE_SYSTEM.DeleteDirectory(ExtractedFolderPath);

	// Activate all standard script modules.
	// After engine is initialized, we should activate the modules.
	std::vector<FEUUID> ModulesIDsToActivate = RESOURCE_MANAGER.GetNativeScriptModuleIDList();
	for (size_t i = 0; i < ModulesIDsToActivate.size(); i++)
	{
		ActivateNativeScriptModule(RESOURCE_MANAGER.GetNativeScriptModule(ModulesIDsToActivate[i]));
	}

	FENativeScriptModule* ModuleWithCameraScripts = RESOURCE_MANAGER.GetNativeScriptModule(FEEngineResourceIDs::CameraScriptsModule);
	if (ModuleWithCameraScripts == nullptr)
	{
		LOG.Add("can't find module with camera scripts in FENativeScriptSystem::FENativeScriptSystem", "FE_LOG_LOADING", FE_LOG_ERROR);
		return;
	}

	// Free camera
	FEPrefab* FreeCameraPrefab = RESOURCE_MANAGER.CreatePrefab("Free camera prefab", FEEngineResourceIDs::FreeCameraPrefab);
	FreeCameraPrefab->SetTag(ENGINE_RESOURCE_TAG);

	FEScene* PrefabScene = FreeCameraPrefab->GetScene();

	FEEntity* CameraEntity = PrefabScene->CreateEntity("Free camera");
	CameraEntity->AddComponent<FECameraComponent>();
	CameraEntity->AddComponent<FENativeScriptComponent>();
	InitializeScriptComponent(CameraEntity, ModuleWithCameraScripts->GetID(), "FreeCameraController");

	// Model view camera
	FEPrefab* ModelViewCameraPrefab = RESOURCE_MANAGER.CreatePrefab("Model view camera prefab", FEEngineResourceIDs::ModelViewCameraPrefab);
	ModelViewCameraPrefab->SetTag(ENGINE_RESOURCE_TAG);

	PrefabScene = ModelViewCameraPrefab->GetScene();

	CameraEntity = PrefabScene->CreateEntity("Model view camera");
	CameraEntity->AddComponent<FECameraComponent>();
	CameraEntity->AddComponent<FENativeScriptComponent>();
	InitializeScriptComponent(CameraEntity, ModuleWithCameraScripts->GetID(), "ModelViewCameraController");
}

void FENativeScriptSystem::RegisterOnComponentCallbacks()
{
	SCENE_MANAGER.RegisterOnComponentConstructCallback<FENativeScriptComponent>(OnMyComponentAdded);
	SCENE_MANAGER.RegisterOnComponentDestroyCallback<FENativeScriptComponent>(OnMyComponentDestroy);
}

void FENativeScriptSystem::OnMyComponentAdded(FEEntity* Entity)
{
	if (Entity == nullptr || !Entity->HasComponent<FENativeScriptComponent>())
		return;

	FENativeScriptComponent& NativeScriptComponent = Entity->GetComponent<FENativeScriptComponent>();
}

void FENativeScriptSystem::OnMyComponentDestroy(FEEntity* Entity, bool bIsSceneClearing)
{
	if (Entity == nullptr || !Entity->HasComponent<FENativeScriptComponent>())
		return;

	FENativeScriptComponent& NativeScriptComponent = Entity->GetComponent<FENativeScriptComponent>();
	NativeScriptComponent.OnDestroy();

	delete NativeScriptComponent.FailedToLoadData;
	NativeScriptComponent.FailedToLoadData = nullptr;
}

FENativeScriptSystem::~FENativeScriptSystem() {};

void FENativeScriptSystem::Update(double DeltaTime)
{
	std::vector<FEScene*> ActiveGameModeScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::Active | FESceneFlag::GameMode);
	for (FEScene* Scene : ActiveGameModeScenes)
	{
		std::vector<FEEntity*> Entities = Scene->GetEntityListWithComponent<FENativeScriptComponent>();

		for (size_t i = 0; i < Entities.size(); i++)
		{
			FENativeScriptComponent& NativeScriptComponent = Entities[i]->GetComponent<FENativeScriptComponent>();
			if (NativeScriptComponent.IsInitialized())
				NativeScriptComponent.OnUpdate(DeltaTime);
		}
	}

	std::vector<FEScene*> ActiveEditorScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::Active | FESceneFlag::EditorMode);
	for (FEScene* Scene : ActiveEditorScenes)
	{
		std::vector<FEEntity*> Entities = Scene->GetEntityListWithComponent<FENativeScriptComponent>();

		for (size_t i = 0; i < Entities.size(); i++)
		{
			FENativeScriptComponent& NativeScriptComponent = Entities[i]->GetComponent<FENativeScriptComponent>();
			if (NativeScriptComponent.IsInitialized() && NativeScriptComponent.ScriptData->bRunInEditor)
				NativeScriptComponent.OnUpdate(DeltaTime);
		}
	}
}

void FENativeScriptSystem::CopyVariableValuesInternal(FENativeScriptComponent* SourceComponent, FENativeScriptComponent* TargetComponent)
{
	if (SourceComponent == nullptr)
	{
		LOG.Add("FENativeScriptSystem::CopyVariableValuesInternal failed to copy variable values from null component.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	if (SourceComponent->CoreInstance == nullptr)
	{
		LOG.Add("FENativeScriptSystem::CopyVariableValuesInternal failed to copy variable values from component with null core instance.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	if (TargetComponent == nullptr)
	{
		LOG.Add("FENativeScriptSystem::CopyVariableValuesInternal failed to copy variable values to null component.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	if (TargetComponent->CoreInstance == nullptr)
	{
		LOG.Add("FENativeScriptSystem::CopyVariableValuesInternal failed to copy variable values to component with null core instance.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	std::unordered_map<std::string, FEScriptVariableInfo> SourceVariables = GetVariablesRegistry(SourceComponent->CoreInstance->ParentEntity);
	std::unordered_map<std::string, FEScriptVariableInfo> TargetVariables = GetVariablesRegistry(TargetComponent->CoreInstance->ParentEntity);

	auto VariableIterator = SourceVariables.begin();
	while (VariableIterator != SourceVariables.end())
	{
		std::string VariableName = VariableIterator->first;
		FEScriptVariableInfo VariableInfo = VariableIterator->second;

		if (TargetVariables.find(VariableName) == TargetVariables.end())
			continue;

		FEScriptVariableInfo TargetVariableInfo = TargetVariables[VariableName];
		if (VariableInfo.Type != TargetVariableInfo.Type)
			continue;

		std::any VariableValue = VariableInfo.Getter(SourceComponent->GetCoreInstance());
		TargetVariableInfo.Setter(TargetComponent->GetCoreInstance(), VariableValue);

		VariableIterator++;
	}
}

void FENativeScriptSystem::DuplicateNativeScriptComponent(FEEntity* SourceEntity, FEEntity* TargetEntity)
{
	if (SourceEntity == nullptr)
	{
		LOG.Add("FENativeScriptSystem::DuplicateNativeScriptComponent failed to duplicate script component from null entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	if (TargetEntity == nullptr)
	{
		LOG.Add("FENativeScriptSystem::DuplicateNativeScriptComponent failed to duplicate script component to null entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	if (!SourceEntity->HasComponent<FENativeScriptComponent>())
	{
		LOG.Add("FENativeScriptSystem::DuplicateNativeScriptComponent failed to duplicate script component from entity without FENativeScriptComponent.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}
		
	if (TargetEntity->HasComponent<FENativeScriptComponent>())
	{
		LOG.Add("FENativeScriptSystem::DuplicateNativeScriptComponent failed to duplicate script component to entity with FENativeScriptComponent.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}
	
	FENativeScriptComponent& SourceComponent = SourceEntity->GetComponent<FENativeScriptComponent>();
	TargetEntity->AddComponent<FENativeScriptComponent>();
	NATIVE_SCRIPT_SYSTEM.InitializeComponentInternal(TargetEntity, TargetEntity->GetComponent<FENativeScriptComponent>(), SourceComponent.GetModuleID(), *SourceComponent.ScriptData);
	NATIVE_SCRIPT_SYSTEM.CopyVariableValuesInternal(&SourceComponent, &TargetEntity->GetComponent<FENativeScriptComponent>());
}

void FENativeScriptSystem::SaveVariableToJSON(Json::Value& Root, FEScriptVariableInfo& VariableInfo, FENativeScriptCore* Core)
{
	if (Core == nullptr)
	{
		LOG.Add("FENativeScriptSystem::SaveVariableToJSON Core is nullptr", "FE_SCRIPT_SYSTEM", FE_LOG_WARNING);
		return;
	}

	std::string VariableName = VariableInfo.Name;
	Root[VariableName]["Name"] = VariableName;
	Root[VariableName]["Type"] = VariableInfo.Type;

	if (VariableInfo.Type.find("vector<") != std::string::npos || VariableInfo.Type.find("std::vector<") != std::string::npos)
	{
		if (VariableInfo.Type.find("float>") != std::string::npos) SaveArrayVariableTTypeToJSON<float>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type.find("int>") != std::string::npos) SaveArrayVariableTTypeToJSON<int>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type.find("bool>") != std::string::npos) SaveArrayVariableTTypeToJSON<bool>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type.find("std::string>") != std::string::npos) SaveArrayVariableTTypeToJSON<std::string>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type.find("glm::vec2>") != std::string::npos) SaveArrayVariableTTypeToJSON<glm::vec2>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type.find("glm::vec3>") != std::string::npos) SaveArrayVariableTTypeToJSON<glm::vec3>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type.find("glm::vec4>") != std::string::npos) SaveArrayVariableTTypeToJSON<glm::vec4>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
	}
	else
	{
		if (VariableInfo.Type == "int") SaveVariableTTypeToJSON<int>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "float") SaveVariableTTypeToJSON<float>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "double") SaveVariableTTypeToJSON<double>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "bool") SaveVariableTTypeToJSON<bool>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "glm::vec2") SaveVariableTTypeToJSON<glm::vec2>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "glm::vec3") SaveVariableTTypeToJSON<glm::vec3>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "glm::vec4") SaveVariableTTypeToJSON<glm::vec4>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "glm::quat") SaveVariableTTypeToJSON<glm::quat>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "std::string") SaveVariableTTypeToJSON<std::string>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
		else if (VariableInfo.Type == "FEPrefab*") SaveVariableTTypeToJSON<FEPrefab*>(Root[VariableName]["Value"], VariableInfo.Getter(Core));
	}
}

Json::Value FENativeScriptSystem::NativeScriptComponentToJson(FEEntity* Entity)
{
	Json::Value Root;
	FENativeScriptComponent& NativeScriptComponent = Entity->GetComponent<FENativeScriptComponent>();

	if (NativeScriptComponent.IsFailedToLoad())
	{
		Root = NativeScriptComponent.FailedToLoadData->RawData;
		return Root;
	}

	Root["ModuleID"] = UNIQUE_ID.ToString(NativeScriptComponent.ModuleID);
	Root["Name"] = NativeScriptComponent.GetScriptData()->Name;

	Json::Value VariablesRoot;
	std::unordered_map<std::string, FEScriptVariableInfo> Variables = NATIVE_SCRIPT_SYSTEM.GetVariablesRegistry(Entity);

	auto VariableIterator = Variables.begin();
	while (VariableIterator != Variables.end())
	{
		NATIVE_SCRIPT_SYSTEM.SaveVariableToJSON(VariablesRoot, VariableIterator->second, NativeScriptComponent.GetCoreInstance());
		VariableIterator++;
	}
	Root["Variables"] = VariablesRoot;

	return Root;
}

void FENativeScriptSystem::LoadVariableFromJSON(Json::Value& Root, FEScriptVariableInfo& VariableInfo, FENativeScriptCore* Core)
{
	if (Core == nullptr)
	{
		LOG.Add("FENativeScriptSystem::LoadVariableFromJSON Core is nullptr", "FE_SCRIPT_SYSTEM", FE_LOG_WARNING);
		return;
	}

	std::string VariableName = VariableInfo.Name;
	if (VariableInfo.Type != Root["Type"].asString())
	{
		LOG.Add("FENativeScriptSystem::LoadVariableFromJSON failed to load variable with name: " + VariableName + " because types are different.", "FE_SCRIPT_SYSTEM", FE_LOG_WARNING);
		return;
	}

	if (!Root.isMember("Value"))
		return;

	if (VariableInfo.Type.find("vector<") != std::string::npos || VariableInfo.Type.find("std::vector<") != std::string::npos)
	{
		if (VariableInfo.Type.find("float>") != std::string::npos) VariableInfo.Setter(Core, LoadArrayVariableTTypeToJSON<float>(Root["Value"]));
		else if (VariableInfo.Type.find("int>") != std::string::npos) VariableInfo.Setter(Core, LoadArrayVariableTTypeToJSON<int>(Root["Value"]));
		else if (VariableInfo.Type.find("bool>") != std::string::npos) VariableInfo.Setter(Core, LoadArrayVariableTTypeToJSON<bool>(Root["Value"]));
		else if (VariableInfo.Type.find("std::string>") != std::string::npos) VariableInfo.Setter(Core, LoadArrayVariableTTypeToJSON<std::string>(Root["Value"]));
		else if (VariableInfo.Type.find("glm::vec2>") != std::string::npos) VariableInfo.Setter(Core, LoadArrayVariableTTypeToJSON<glm::vec2>(Root["Value"]));
		else if (VariableInfo.Type.find("glm::vec3>") != std::string::npos) VariableInfo.Setter(Core, LoadArrayVariableTTypeToJSON<glm::vec3>(Root["Value"]));
		else if (VariableInfo.Type.find("glm::vec4>") != std::string::npos) VariableInfo.Setter(Core, LoadArrayVariableTTypeToJSON<glm::vec4>(Root["Value"]));
	}
	else
	{
		if (VariableInfo.Type == "int") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<int>(Root["Value"]));
		else if (VariableInfo.Type == "float") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<float>(Root["Value"]));
		else if (VariableInfo.Type == "double") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<double>(Root["Value"]));
		else if (VariableInfo.Type == "bool") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<bool>(Root["Value"]));
		else if (VariableInfo.Type == "glm::vec2") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<glm::vec2>(Root["Value"]));
		else if (VariableInfo.Type == "glm::vec3") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<glm::vec3>(Root["Value"]));
		else if (VariableInfo.Type == "glm::vec4") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<glm::vec4>(Root["Value"]));
		else if (VariableInfo.Type == "glm::quat") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<glm::quat>(Root["Value"]));
		else if (VariableInfo.Type == "std::string") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<std::string>(Root["Value"]));
		else if (VariableInfo.Type == "FEPrefab*") VariableInfo.Setter(Core, LoadVariableTTypeToJSON<FEPrefab*>(Root["Value"]));
	}
}

void FENativeScriptSystem::NativeScriptComponentFromJson(FEEntity* Entity, const Json::Value& Root)
{
	if (Entity == nullptr)
	{
		LOG.Add("FENativeScriptSystem::NativeScriptComponentFromJson Entity is nullptr", "FE_LOG_ECS", FE_LOG_WARNING);
		return;
	}

	const FEUUID ModuleID = UNIQUE_ID.FromString(Root["ModuleID"].asString());
	if (UNIQUE_ID.IsNull(ModuleID))
	{
		LOG.Add("FENativeScriptSystem::NativeScriptComponentFromJson failed to get ModuleID from JSON.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	std::string ScriptName = Root["Name"].asString();
	if (ScriptName.empty())
	{
		LOG.Add("FENativeScriptSystem::NativeScriptComponentFromJson failed to get ScriptName from JSON.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	// After this point if we fail to initialize script component, we should add failed to load data to entity.
	Entity->AddComponent<FENativeScriptComponent>();
	if (!NATIVE_SCRIPT_SYSTEM.InitializeScriptComponent(Entity, ModuleID, ScriptName))
	{
		LOG.Add("FENativeScriptSystem::NativeScriptComponentFromJson failed to initialize script component.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		NATIVE_SCRIPT_SYSTEM.AddFailedToLoadData(Entity, ModuleID, Root);
		return;
	}

	FENativeScriptComponent& NativeScriptComponent = Entity->GetComponent<FENativeScriptComponent>();
	std::unordered_map<std::string, FEScriptVariableInfo> Variables = NATIVE_SCRIPT_SYSTEM.GetVariablesRegistry(Entity);

	auto VariableIterator = Variables.begin();
	while (VariableIterator != Variables.end())
	{
		std::string VariableName = VariableIterator->first;
		Json::Value VariableRoot = Root["Variables"][VariableName];
		if (VariableRoot.isNull())
		{
			VariableIterator++;
			continue;
		}

		NATIVE_SCRIPT_SYSTEM.LoadVariableFromJSON(VariableRoot, VariableIterator->second, NativeScriptComponent.GetCoreInstance());
		VariableIterator++;
	}
}

bool FENativeScriptSystem::InitializeComponentInternal(FEEntity* Entity, FENativeScriptComponent& NativeScriptComponent, const FEUUID& ActiveModuleID, FEScriptData& ScriptData)
{
	if (Entity == nullptr)
	{
		LOG.Add("FENativeScriptSystem::InitializeComponentInternal failed to add script component to null entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (UNIQUE_ID.IsNull(ActiveModuleID))
	{
		LOG.Add("FENativeScriptSystem::InitializeComponentInternal failed to add script component to entity with empty ModuleID.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	FEScene* Scene = Entity->GetParentScene();
	if (Scene == nullptr)
	{
		LOG.Add("FENativeScriptSystem::InitializeComponentInternal failed to add script component to entity without parent scene.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}
	
	NativeScriptComponent.CoreInstance = ScriptData.ConstructorFunction();
	NativeScriptComponent.ModuleID = ActiveModuleID;
	NativeScriptComponent.CoreInstance->ParentEntity = Entity;
	NativeScriptComponent.ScriptData = &ScriptData;

	if (Scene->HasFlag(FESceneFlag::EditorMode))
	{
		if (ScriptData.bRunInEditor)
			NativeScriptComponent.Awake();
	}
	else if (Scene->HasFlag(FESceneFlag::GameMode))
	{
		NativeScriptComponent.Awake();
	}

	return true;
}

void FENativeScriptSystem::AddFailedToLoadData(FEEntity* Entity, const FEUUID& ModuleID, Json::Value RawData)
{
	if (Entity == nullptr)
	{
		LOG.Add("FENativeScriptSystem::AddFailedToLoadData failed to add failed to load data to null entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	if (UNIQUE_ID.IsNull(ModuleID))
	{
		LOG.Add("FENativeScriptSystem::AddFailedToLoadData failed to add failed to load data to entity with empty ModuleID.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	FENativeScriptFailedToLoadData* FailedToLoadData = new FENativeScriptFailedToLoadData();
	FailedToLoadData->ModuleID = ModuleID;
	FailedToLoadData->RawData = RawData;

	Entity->AddComponent<FENativeScriptComponent>();
	Entity->GetComponent<FENativeScriptComponent>().FailedToLoadData = FailedToLoadData;
}

FENativeScriptModule* FENativeScriptSystem::GetActiveModule(const FEUUID& ModuleID)
{
	auto ModuleIterator = ActiveModules.find(ModuleID);
	if (ModuleIterator == ActiveModules.end())
	{
		LOG.Add("FENativeScriptSystem::GetActiveModule failed to find active module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return nullptr;
	}

	return ModuleIterator->second;
}

std::vector<std::string> FENativeScriptSystem::GetActiveModuleScriptNameList(const FEUUID& ModuleID)
{
	FENativeScriptModule* Module = GetActiveModule(ModuleID);
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetActiveModuleScriptNameList failed to find active module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::vector<std::string>();
	}

	std::vector<std::string> Result;

	auto Iterator = Module->Registry.begin();
	while (Iterator != Module->Registry.end())
	{
		std::string ScriptName = Iterator->first;
		Result.push_back(ScriptName);

		Iterator++;
	}

	return Result;
}

std::vector<FEUUID> FENativeScriptSystem::GetActiveModuleIDList()
{
	std::vector<FEUUID> Result;

	auto Iterator = ActiveModules.begin();
	while (Iterator != ActiveModules.end())
	{
		FEUUID ModuleID = Iterator->second->GetID();
		Result.push_back(ModuleID);

		Iterator++;
	}

	return Result;
}

bool FENativeScriptSystem::InitializeScriptComponent(FEEntity* Entity, const FEUUID& ActiveModuleID, std::string ScriptName)
{
	if (Entity == nullptr)
	{
		LOG.Add("FENativeScriptSystem::InitializeScriptComponent failed to add script component to null entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (UNIQUE_ID.IsNull(ActiveModuleID))
	{
		LOG.Add("FENativeScriptSystem::InitializeScriptComponent failed to add script component to entity with empty ActiveModuleID.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (ScriptName.empty())
	{
		LOG.Add("FENativeScriptSystem::InitializeScriptComponent failed to add script component to entity with empty ScriptName.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	FENativeScriptModule* ActiveModule = GetActiveModule(ActiveModuleID);
	if (ActiveModule == nullptr)
	{
		LOG.Add("FENativeScriptSystem::InitializeScriptComponent failed to find active module with ID: " + UNIQUE_ID.ToString(ActiveModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (ActiveModule->Registry.find(ScriptName) == ActiveModule->Registry.end())
	{
		LOG.Add("FENativeScriptSystem::InitializeScriptComponent failed to find script with name: " + ScriptName + " in module with ID: " + UNIQUE_ID.ToString(ActiveModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (!Entity->HasComponent<FENativeScriptComponent>())
	{
		LOG.Add("FENativeScriptSystem::InitializeScriptComponent failed because entity does not have FENativeScriptComponent.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (!InitializeComponentInternal(Entity, Entity->GetComponent<FENativeScriptComponent>(), ActiveModuleID, ActiveModule->Registry[ScriptName]))
	{
		LOG.Add("FENativeScriptSystem::InitializeScriptComponent failed to initialize script component.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	return true;
}

std::unordered_map<std::string, FEScriptVariableInfo> FENativeScriptSystem::GetVariablesRegistry(FEEntity* Entity)
{
	if (Entity == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetVariablesRegistry failed to get field registry from null entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::unordered_map<std::string, FEScriptVariableInfo>();
	}

	if (!Entity->HasComponent<FENativeScriptComponent>())
	{
		LOG.Add("FENativeScriptSystem::GetVariablesRegistry failed to get field registry from entity without FENativeScriptComponent.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::unordered_map<std::string, FEScriptVariableInfo>();
	}

	FENativeScriptComponent& NativeScriptComponent = Entity->GetComponent<FENativeScriptComponent>();
	FENativeScriptModule* Module = RESOURCE_MANAGER.GetNativeScriptModule(NativeScriptComponent.ModuleID);
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetVariablesRegistry failed to find module with ID: " + UNIQUE_ID.ToString(NativeScriptComponent.ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::unordered_map<std::string, FEScriptVariableInfo>();
	}

	if (!Module->IsLoadedToMemory() || GetActiveModule(NativeScriptComponent.ModuleID) == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetVariablesRegistry failed to find active module with ID: " + UNIQUE_ID.ToString(NativeScriptComponent.ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::unordered_map<std::string, FEScriptVariableInfo>();
	}

	return Module->Registry[NativeScriptComponent.GetScriptData()->Name].VariablesRegistry;
}

std::unordered_map<std::string, FEScriptVariableInfo> FENativeScriptSystem::GetVariablesRegistry(const FEUUID& ModuleID, std::string ScriptName)
{
	FENativeScriptModule* Module = RESOURCE_MANAGER.GetNativeScriptModule(ModuleID);
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetVariablesRegistry failed to find module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::unordered_map<std::string, FEScriptVariableInfo>();
	}

	if (!Module->IsLoadedToMemory() || GetActiveModule(ModuleID) == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetVariablesRegistry failed to find active module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::unordered_map<std::string, FEScriptVariableInfo>();
	}

	if (Module->Registry.find(ScriptName) == Module->Registry.end())
	{
		LOG.Add("FENativeScriptSystem::GetVariablesRegistry failed to find script with name: " + ScriptName + " in module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return std::unordered_map<std::string, FEScriptVariableInfo>();
	}

	return Module->Registry[ScriptName].VariablesRegistry;
}

bool FENativeScriptSystem::ActivateNativeScriptModule(const FEUUID& ModuleID)
{
	FENativeScriptModule* Module = RESOURCE_MANAGER.GetNativeScriptModule(ModuleID);
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to find module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (ActiveModules.find(Module->GetID()) != ActiveModules.end())
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed because module with ID: " + UNIQUE_ID.ToString(ModuleID) + " is already activated.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

#ifndef FOCAL_ENGINE_SHARED
	if (!STATIC_CORE_SCRIPT_MANAGER.HaveModuleWithID(Module->GetID()))
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule(STATIC) failed because module with ID: " + UNIQUE_ID.ToString(ModuleID) + " is not registered.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}
#endif //  FOCAL_ENGINE_SHARED

	return ActivateNativeScriptModule(Module);
}

// Included in .cpp rather than .h to prevent engine version macros from being
// exposed to script DLLs built in header-only mode (ENGINE_HEADERS_ONLY).
// Script DLLs capture their own build version at compile time, allowing the
// engine to detect version mismatches when loading them at runtime.
#include "Core/VersionInfo/FOCAL_ENGINE_Version.h"
#include "SubSystems/FEBasicApplication/VersionInfo/FEVersionInfo.h"
FE_DEFINE_VERSION_INFO(FOCAL_ENGINE_)

bool FENativeScriptSystem::ActivateNativeScriptModule(FENativeScriptModule* Module)
{
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to activate null module.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (ActiveModules.find(Module->GetID()) != ActiveModules.end())
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed because module with ID: " + UNIQUE_ID.ToString(Module->GetID()) + " is already activated.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (Module->IsLoadedToMemory())
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed because module with ID: " + UNIQUE_ID.ToString(Module->GetID()) + " is already loaded to memory.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

#ifdef FOCAL_ENGINE_SHARED
	// First we need to extract the DLL and PDB files to a temporary directory.
	std::string ExtractedFolderPath = FILE_SYSTEM.GetCurrentWorkingPath() + "/ExtractedNativeScripts/";
	if (!FILE_SYSTEM.DoesDirectoryExist(ExtractedFolderPath))
		FILE_SYSTEM.MakeDirectory(ExtractedFolderPath);

	ExtractedFolderPath += UNIQUE_ID.ToString(Module->GetID()) + "/";
	if (!FILE_SYSTEM.DoesDirectoryExist(ExtractedFolderPath))
		FILE_SYSTEM.MakeDirectory(ExtractedFolderPath);

	FEAssetPackageAssetInfo AssetInfo;

#ifdef _DEBUG
	AssetInfo = Module->ScriptAssetPackage->GetAssetInfo(Module->DebugDLLAssetID);
	std::string DLLPath = ExtractedFolderPath + AssetInfo.Name;
	if (!Module->ScriptAssetPackage->ExportAssetToFile(Module->DebugDLLAssetID, DLLPath))
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to extract DLL file from asset package.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	std::string PDBPath = "";
	if (!UNIQUE_ID.IsNull(Module->DebugPDBAssetID))
	{
		AssetInfo = Module->ScriptAssetPackage->GetAssetInfo(Module->DebugPDBAssetID);
		if (!Module->ScriptAssetPackage->ExportAssetToFile(Module->DebugPDBAssetID, ExtractedFolderPath + AssetInfo.Name))
		{
			LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to extract PDB file from asset package.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
			return false;
		}
	}

	Module->ExtractedPDBPath = PDBPath;
#else
	AssetInfo = Module->ScriptAssetPackage->GetAssetInfo(Module->ReleaseDLLAssetID);
	std::string DLLPath = ExtractedFolderPath + AssetInfo.Name;
	if (!Module->ScriptAssetPackage->ExportAssetToFile(Module->ReleaseDLLAssetID, DLLPath))
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to extract DLL file from asset package.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}
#endif
	
	// Without SEM_FAILCRITICALERRORS Windows shows message box that blocks application when DLL is damaged, error is logged below instead.
	DWORD PreviousErrorMode = 0;
	SetThreadErrorMode(SEM_FAILCRITICALERRORS, &PreviousErrorMode);
	HMODULE DLLHandle = LoadLibraryA(DLLPath.c_str());
	const DWORD ErrorMessageID = DLLHandle == nullptr ? ::GetLastError() : 0;
	SetThreadErrorMode(PreviousErrorMode, nullptr);
	if (!DLLHandle)
	{
		if (ErrorMessageID == 0)
		{
			LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to load DLL: " + DLLPath + " without error message.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
			return false;
		}

		LPSTR MessageBuffer = nullptr;
		size_t Size = FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
									 NULL, ErrorMessageID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPSTR)&MessageBuffer, 0, NULL);

		std::string StringMessage(MessageBuffer, Size);
		LocalFree(MessageBuffer);

		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to load DLL: " + DLLPath + " with error: " + StringMessage, "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	// Ensuring that the DLL has the required functions.
	typedef char* (*Get_ModuleID_Function)(void);
	Get_ModuleID_Function GetModuleID = (Get_ModuleID_Function)GetProcAddress(DLLHandle, "GetModuleID");
	if (!GetModuleID)
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to get GetModuleID function from DLL: " + DLLPath, "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		FreeLibrary(DLLHandle);
		return false;
	}

	typedef bool (*IsCompiledInDebugMode_Function)(void);
	IsCompiledInDebugMode_Function IsCompiledInDebugMode = (IsCompiledInDebugMode_Function)GetProcAddress(DLLHandle, "IsCompiledInDebugMode");
	if (IsCompiledInDebugMode)
	{
		bool bDLLInDebug = IsCompiledInDebugMode();

#ifdef _DEBUG
		if (!bDLLInDebug)
		{
			LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed because DLL with path: " + DLLPath + " was compiled in release mode, while engine is in debug mode.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
			FreeLibrary(DLLHandle);
			return false;
		}
#else
		if (bDLLInDebug)
		{
			LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed because DLL with path: " + DLLPath + " was compiled in debug mode, while engine is in release mode.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
			FreeLibrary(DLLHandle);
			return false;
		}
#endif
	}

	// FE_FIX_ME: Instead of timestamp we should use engine git commit hash and dirty flag.
	typedef unsigned long long (*Get_EngineHeaders_BuildVersion_Function)(void);
	Get_EngineHeaders_BuildVersion_Function GetEngineHeadersBuildVersion = (Get_EngineHeaders_BuildVersion_Function)GetProcAddress(DLLHandle, "GetEngineHeadersBuildVersion");
	if (GetEngineHeadersBuildVersion)
	{
		unsigned long long EngineHeadersBuildVersion = GetEngineHeadersBuildVersion();
		std::string BuildTimestamp = GetFOCAL_ENGINE_VersionInfo().BuildTimestamp;
		// Remove quotes from the timestamp.
		BuildTimestamp.erase(std::remove_if(BuildTimestamp.begin(), BuildTimestamp.end(),
			[](char Character) { return Character == '\"'; }),
			BuildTimestamp.end());

		unsigned long long EngineBuildVersion = std::stoull(BuildTimestamp);
		if (EngineHeadersBuildVersion != EngineBuildVersion)
		{
			// Currently we will just log this error, but in the future we should handle this more gracefully.
			LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule is loading DLL with path: " + DLLPath + " that was compiled with different engine headers version, that could lead to crashes.", "FE_SCRIPT_SYSTEM", FE_LOG_WARNING);
		}
	}

	std::string DLLModuleID = GetModuleID();
	if (DLLModuleID.empty())
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to get proper DLLModuleID from DLL: " + DLLPath, "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		FreeLibrary(DLLHandle);
		return false;
	}

	typedef void* (*Get_Script_Registry_Function)(void);
	Get_Script_Registry_Function GetScriptRegistry = (Get_Script_Registry_Function)GetProcAddress(DLLHandle, "GetScriptRegistry");
	if (!GetScriptRegistry)
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to get GetScriptRegistry function from DLL: " + DLLPath, "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		FreeLibrary(DLLHandle);
		return false;
	}

	void* RawDLLRegistry = GetScriptRegistry();
	if (!RawDLLRegistry)
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule failed to get ScriptRegistry from DLL: " + DLLPath, "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		FreeLibrary(DLLHandle);
		return false;
	}

	std::unordered_map<std::string, FEScriptData>* DLLRegistry = (std::unordered_map<std::string, FEScriptData>*)RawDLLRegistry;

	Module->bIsLoadedToMemory = true;
	Module->DLLHandle = DLLHandle;
	Module->ExtractedDLLPath = DLLPath;

	// Manually copy the registry to the loaded modules.
	auto Iterator = DLLRegistry->begin();
	while (Iterator != DLLRegistry->end())
	{
		Module->Registry[Iterator->first].bRunInEditor = Iterator->second.bRunInEditor;
		Module->Registry[Iterator->first].Name = Iterator->second.Name;
		Module->Registry[Iterator->first].ConstructorFunction = Iterator->second.ConstructorFunction;
		Module->Registry[Iterator->first].VariablesRegistry = Iterator->second.VariablesRegistry;
		Iterator++;
	}
#else
	if (!STATIC_CORE_SCRIPT_MANAGER.HaveModuleWithID(Module->GetID()))
	{
		LOG.Add("FENativeScriptSystem::ActivateNativeScriptModule(STATIC) failed because module with ID: " + UNIQUE_ID.ToString(Module->GetID()) + " is not registered.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	Module->bIsLoadedToMemory = true;
	Module->DLLHandle = nullptr;
	Module->ExtractedDLLPath = "";
	Module->Registry = STATIC_CORE_SCRIPT_MANAGER.GetRegistryForModuleWithID(Module->GetID());
#endif //  FOCAL_ENGINE_SHARED

	ActiveModules[Module->GetID()] = Module;
	return true;
}

bool FENativeScriptSystem::DeactivateNativeScriptModule(const FEUUID& ModuleID)
{
	FENativeScriptModule* Module = RESOURCE_MANAGER.GetNativeScriptModule(ModuleID);
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::DeactivateNativeScriptModule failed to find module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (ActiveModules.find(Module->GetID()) == ActiveModules.end())
	{
		LOG.Add("FENativeScriptSystem::DeactivateNativeScriptModule failed because module with ID: " + UNIQUE_ID.ToString(ModuleID) + " is not activated.", "FE_SCRIPT_SYSTEM", FE_LOG_WARNING);
		return true;
	}

	return DeactivateNativeScriptModule(Module);
}

bool FENativeScriptSystem::DeactivateNativeScriptModule(FENativeScriptModule* Module)
{
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::DeactivateNativeScriptModule failed to deactivate null module.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	if (ActiveModules.find(Module->GetID()) == ActiveModules.end())
	{
		LOG.Add("FENativeScriptSystem::DeactivateNativeScriptModule failed because module with ID: " + UNIQUE_ID.ToString(Module->GetID()) + " is not activated.", "FE_SCRIPT_SYSTEM", FE_LOG_WARNING);
		return true;
	}

	if (!Module->IsLoadedToMemory())
	{
		LOG.Add("FENativeScriptSystem::DeactivateNativeScriptModule failed because module with ID: " + UNIQUE_ID.ToString(Module->GetID()) + " is not loaded to memory.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	// We should delete all script components associated with this module.
	ComponentsClearOnModuleDeactivate(Module);
	Module->Registry.clear();

	FreeLibrary(Module->DLLHandle);
	Module->bIsLoadedToMemory = false;
	Module->DLLHandle = nullptr;
	if (!Module->ExtractedDLLPath.empty())
	{
		FILE_SYSTEM.RemoveFile(Module->ExtractedDLLPath);
		Module->ExtractedDLLPath = "";
	}
		
	if (!Module->ExtractedPDBPath.empty())
	{
		FILE_SYSTEM.RemoveFile(Module->ExtractedPDBPath);
		Module->ExtractedPDBPath = "";
	}

	std::string ExtractedFolderPath = FILE_SYSTEM.GetCurrentWorkingPath() + "/ExtractedNativeScripts/";
	ExtractedFolderPath += UNIQUE_ID.ToString(Module->GetID()) + "/";
	if (FILE_SYSTEM.DoesDirectoryExist(ExtractedFolderPath))
		FILE_SYSTEM.DeleteDirectory(ExtractedFolderPath);

	ActiveModules.erase(Module->GetID());
	return true;
}

void FENativeScriptSystem::RemoveComponentsFromScene(FEScene* Scene, const FEUUID& ModuleID)
{
	std::vector<FEEntity*> Entities = Scene->GetEntityListWithComponent<FENativeScriptComponent>();

	for (size_t i = 0; i < Entities.size(); i++)
	{
		FENativeScriptComponent& NativeScriptComponent = Entities[i]->GetComponent<FENativeScriptComponent>();
		if (NativeScriptComponent.ModuleID == ModuleID)
		{
			NativeScriptComponent.OnDestroy();
			Entities[i]->RemoveComponent<FENativeScriptComponent>();
		}
	}
}

void FENativeScriptSystem::ComponentsClearOnModuleDeactivate(FENativeScriptModule* Module)
{
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::ComponentsClearOnModuleDeactivate failed to clear components on null module.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	std::vector<FEScene*> ActiveScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::Active);
	for (FEScene* Scene : ActiveScenes)
		RemoveComponentsFromScene(Scene, Module->GetID());

	// Besides active scenes, we should also check prefab internal scenes.
	
	// TO DO: That is an interesting way of handling prefabs scenes, but I am not sure if it is the best way.
	//std::vector<FEScene*> PrefabInternalScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::PrefabInternal);

	std::vector<FEUUID> PrefabIDList = RESOURCE_MANAGER.GetPrefabIDList();
	for (size_t i = 0; i < PrefabIDList.size(); i++)
	{
		FEPrefab* CurrentPrefab = RESOURCE_MANAGER.GetPrefab(PrefabIDList[i]);
		FEScene* PrefabInternalScene = CurrentPrefab->GetScene();

		if (PrefabInternalScene == nullptr)
			continue;

		RemoveComponentsFromScene(PrefabInternalScene, Module->GetID());
	}
}

void FENativeScriptSystem::GetModuleScriptInstancesFromScene(std::vector<FEModuleScriptInstance>& Result, FEScene* Scene, const FEUUID& ModuleID)
{
	if (Scene == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetModuleScriptInstancesFromScene failed to get components of null scene.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	std::vector<FEEntity*> Entities = Scene->GetEntityListWithComponent<FENativeScriptComponent>();

	for (size_t i = 0; i < Entities.size(); i++)
	{
		FENativeScriptComponent& NativeScriptComponent = Entities[i]->GetComponent<FENativeScriptComponent>();
		if (NativeScriptComponent.ModuleID == ModuleID)
		{
			FEModuleScriptInstance Instance;
			Instance.Scene = Scene;
			Instance.Entity = Entities[i];
			//Instance.NativeScriptComponent = &NativeScriptComponent;
			Instance.ScriptName = NativeScriptComponent.GetScriptData()->Name;

			Result.push_back(Instance);
		}
	}
}

// Returns array of information about components associated with module.
std::vector<FEModuleScriptInstance> FENativeScriptSystem::GetModuleScriptInstances(FENativeScriptModule* Module)
{
	std::vector<FEModuleScriptInstance> Result;
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetModuleScriptInstances failed to get components of null module.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return Result;
	}

	std::vector<FEScene*> ActiveScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::Active);
	for (FEScene* Scene : ActiveScenes)
		GetModuleScriptInstancesFromScene(Result, Scene, Module->GetID());

	// Besides active scenes, we should also check prefab internal scenes.
	std::vector<FEUUID> PrefabIDList = RESOURCE_MANAGER.GetPrefabIDList();
	for (size_t i = 0; i < PrefabIDList.size(); i++)
	{
		FEPrefab* CurrentPrefab = RESOURCE_MANAGER.GetPrefab(PrefabIDList[i]);
		FEScene* PrefabInternalScene = CurrentPrefab->GetScene();

		if (PrefabInternalScene == nullptr)
			continue;

		GetModuleScriptInstancesFromScene(Result, PrefabInternalScene, Module->GetID());
	}

	return Result;
}

void FENativeScriptSystem::GetFailedToLoadModuleScriptInstancesFromScene(std::vector<FEModuleScriptInstance>& Result, FEScene* Scene, const FEUUID& ModuleID)
{
	if (Scene == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetFailedToLoadModuleScriptInstancesFromScene failed to get components of null scene.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	std::vector<FEEntity*> Entities = Scene->GetEntityListWithComponent<FENativeScriptComponent>();
	for (size_t i = 0; i < Entities.size(); i++)
	{
		FENativeScriptComponent& NativeScriptComponent = Entities[i]->GetComponent<FENativeScriptComponent>();
		if (NativeScriptComponent.GetFailedToLoadData() != nullptr && NativeScriptComponent.FailedToLoadData->GetModuleID() == ModuleID)
		{
			FEModuleScriptInstance Instance;
			Instance.Scene = Scene;
			Instance.Entity = Entities[i];

			Json::Value RawData = NativeScriptComponent.FailedToLoadData->GetRawData();
			//std::string ModuleID = RawData["ModuleID"].asString();
			Instance.ScriptName = RawData["Name"].asString();

			Result.push_back(Instance);
		}
	}
}

// Returns array of information about components associated with module that was not loaded properly.
std::vector<FEModuleScriptInstance> FENativeScriptSystem::GetFailedToLoadModuleScriptInstances(FENativeScriptModule* Module)
{
	std::vector<FEModuleScriptInstance> Result;
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::GetFailedToLoadModuleScriptInstances failed to get components of null module.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return Result;
	}

	std::vector<FEScene*> ActiveScenes = SCENE_MANAGER.GetScenesByFlagMask(FESceneFlag::Active);
	for (FEScene* Scene : ActiveScenes)
		GetFailedToLoadModuleScriptInstancesFromScene(Result, Scene, Module->GetID());

	// Besides active scenes, we should also check prefab internal scenes.
	std::vector<FEUUID> PrefabIDList = RESOURCE_MANAGER.GetPrefabIDList();
	for (size_t i = 0; i < PrefabIDList.size(); i++)
	{
		FEPrefab* CurrentPrefab = RESOURCE_MANAGER.GetPrefab(PrefabIDList[i]);
		FEScene* PrefabInternalScene = CurrentPrefab->GetScene();

		if (PrefabInternalScene == nullptr)
			continue;

		GetFailedToLoadModuleScriptInstancesFromScene(Result, PrefabInternalScene, Module->GetID());
	}

	return Result;
}

void FENativeScriptSystem::DeleteNativeScriptModule(const FEUUID& ModuleID)
{
	FENativeScriptModule* Module = RESOURCE_MANAGER.GetNativeScriptModule(ModuleID);
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::DeleteNativeScriptModule failed to find module with ID: " + UNIQUE_ID.ToString(ModuleID), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	DeleteNativeScriptModule(Module);
}

void FENativeScriptSystem::DeleteNativeScriptModule(FENativeScriptModule* Module)
{
	if (Module == nullptr)
	{
		LOG.Add("FENativeScriptSystem::DeleteNativeScriptModule failed to delete null module.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return;
	}

	if (ActiveModules.find(Module->GetID()) != ActiveModules.end())
		DeactivateNativeScriptModule(Module);

	RESOURCE_MANAGER.DeleteNativeScriptModuleInternal(Module);
}

std::any FENativeScriptSystem::CreateEngineLocalScriptVariableCopy(FEScriptVariableInfo& Info, std::any Value)
{
	// TO-DO: Make it more general with more templated magic.
	if (Info.Type == "float") return CreateEngineLocalScriptVariableCopyTemplated<float>(Value);
	else if (Info.Type == "int") return CreateEngineLocalScriptVariableCopyTemplated<int>(Value);
	else if (Info.Type == "bool") return CreateEngineLocalScriptVariableCopyTemplated<bool>(Value);
	else if (Info.Type == "std::string") return CreateEngineLocalScriptVariableCopyTemplated<std::string>(Value);
	else if (Info.Type == "glm::vec2") return CreateEngineLocalScriptVariableCopyTemplated<glm::vec2>(Value);
	else if (Info.Type == "glm::vec3") return CreateEngineLocalScriptVariableCopyTemplated<glm::vec3>(Value);
	else if (Info.Type == "glm::vec4") return CreateEngineLocalScriptVariableCopyTemplated<glm::vec4>(Value);
	else if (Info.Type == "glm::quat") return CreateEngineLocalScriptVariableCopyTemplated<glm::quat>(Value);
	// ************************ FEObject children ************************
	else if (Info.Type == "FEShader*") return CreateEngineLocalScriptVariableCopyTemplated<FEShader*>(Value);
	else if (Info.Type == "FEMesh*") return CreateEngineLocalScriptVariableCopyTemplated<FEMesh*>(Value);
	else if (Info.Type == "FETexture*") return CreateEngineLocalScriptVariableCopyTemplated<FETexture*>(Value);
	else if (Info.Type == "FEMaterial*") return CreateEngineLocalScriptVariableCopyTemplated<FEMaterial*>(Value);
	else if (Info.Type == "FEGameModel*") return CreateEngineLocalScriptVariableCopyTemplated<FEGameModel*>(Value);
	// TO-DO: Think how to make it work with enitity. Right now it is not consistent between editor and game mode scenes.
	//else if (Info.Type == "FEEntity*") return CreateLocalCopy<FEEntity*>(Value);
	else if (Info.Type == "FEFramebuffer*") return CreateEngineLocalScriptVariableCopyTemplated<FEFramebuffer*>(Value);
	else if (Info.Type == "FEPostProcess*") return CreateEngineLocalScriptVariableCopyTemplated<FEPostProcess*>(Value);
	else if (Info.Type == "FEPrefab*") return CreateEngineLocalScriptVariableCopyTemplated<FEPrefab*>(Value);
	// TO-DO: Check if it is working.
	else if (Info.Type == "FEScene*") return CreateEngineLocalScriptVariableCopyTemplated<FEScene*>(Value);
	else if (Info.Type == "FEAssetPackage*") return CreateEngineLocalScriptVariableCopyTemplated<FEAssetPackage*>(Value);
	else if (Info.Type == "FENativeScriptModule*") return CreateEngineLocalScriptVariableCopyTemplated<FENativeScriptModule*>(Value);
	// ************************ Vectors ************************
	else if (Info.Type == "std::vector<float>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<float>>(Value);
	else if (Info.Type == "std::vector<int>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<int>>(Value);
	else if (Info.Type == "std::vector<bool>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<bool>>(Value);
	else if (Info.Type == "std::vector<std::string>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<std::string>>(Value);
	else if (Info.Type == "std::vector<glm::vec2>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<glm::vec2>>(Value);
	else if (Info.Type == "std::vector<glm::vec3>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<glm::vec3>>(Value);
	else if (Info.Type == "std::vector<glm::vec4>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<glm::vec4>>(Value);
	else if (Info.Type == "std::vector<glm::quat>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<glm::quat>>(Value);
	// ************************ FEObject children ************************
	else if (Info.Type == "std::vector<FEShader*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEShader*>>(Value);
	else if (Info.Type == "std::vector<FEMesh*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEMesh*>>(Value);
	else if (Info.Type == "std::vector<FETexture*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FETexture*>>(Value);
	else if (Info.Type == "std::vector<FEMaterial*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEMaterial*>>(Value);
	else if (Info.Type == "std::vector<FEGameModel*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEGameModel*>>(Value);
	// TO-DO: Think how to make it work with enitity. Right now it is not consistent between editor and game mode scenes.
	//else if (Info.Type == "std::vector<FEEntity*>") return CreateLocalCopy<std::vector<FEEntity*>>(Value);
	else if (Info.Type == "std::vector<FEFramebuffer*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEFramebuffer*>>(Value);
	else if (Info.Type == "std::vector<FEPostProcess*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEPostProcess*>>(Value);
	else if (Info.Type == "std::vector<FEPrefab*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEPrefab*>>(Value);
	// TO-DO: Check if it is working.
	else if (Info.Type == "std::vector<FEScene*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEScene*>>(Value);
	else if (Info.Type == "std::vector<FEAssetPackage*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FEAssetPackage*>>(Value);
	else if (Info.Type == "std::vector<FENativeScriptModule*>") return CreateEngineLocalScriptVariableCopyTemplated<std::vector<FENativeScriptModule*>>(Value);

	// If we can't find the type, we will return empty any.
	return std::any();
}

void FENativeScriptSystem::CheckForAlteredVariables(std::vector<FEModuleScriptInstance>& ModuleScriptInstancesToUpdate)
{
	for (size_t i = 0; i < ModuleScriptInstancesToUpdate.size(); i++)
	{
		FENativeScriptComponent& NativeScriptComponent = ModuleScriptInstancesToUpdate[i].Entity->GetComponent<FENativeScriptComponent>();
		std::unordered_map<std::string, FEScriptVariableInfo> Variables = NATIVE_SCRIPT_SYSTEM.GetVariablesRegistry(ModuleScriptInstancesToUpdate[i].Entity);

		FEScriptData* CurrentScriptData = NativeScriptComponent.ScriptData;
		// We need to create an instance of the original core.
		// To have access to the original variable values.
		FENativeScriptCore* OriginalCoreInstance = CurrentScriptData->ConstructorFunction();

		auto VariableIterator = Variables.begin();
		while (VariableIterator != Variables.end())
		{
			FEScriptVariableInfo& VariableInfo = VariableIterator->second;

			std::any OriginalValue = VariableInfo.Getter(OriginalCoreInstance);
			std::any CurrentValue = NativeScriptComponent.GetVariableValueRaw(VariableInfo.Name);

			if (CurrentScriptData->VariablesRegistry.find(VariableInfo.Name) != CurrentScriptData->VariablesRegistry.end())
			{
				if (!IsEqualScriptVariable(VariableInfo, OriginalValue, CurrentValue))
				{
					FEAlteredScriptVariable AlteredVariable;
					AlteredVariable.Name = VariableInfo.Name;

					// We need to create a local(Engine local, not DLL resident) copy of the altered variable.
					// Because after we unload the DLL, we will lose access to the original variable.
					AlteredVariable.AlteredValue = CreateEngineLocalScriptVariableCopy(VariableInfo, CurrentValue);
					
					if (!AlteredVariable.AlteredValue.has_value())
					{
						LOG.Add("FENativeScriptSystem::CheckForAlteredVariables failed to create local copy of altered variable.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
						VariableIterator++;
						continue;
					}

					ModuleScriptInstancesToUpdate[i].AlteredVariables.push_back(AlteredVariable);
				}

			}

			VariableIterator++;
		}

		// Now we can delete the original core instance.
		delete OriginalCoreInstance;
	}
}

bool FENativeScriptSystem::ReloadDLL(FENativeScriptModule* ModuleToUpdate)
{
	if (ModuleToUpdate == nullptr)
	{
		LOG.Add("FENativeScriptSystem::ReloadDLL failed to update null module.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	// First we need to get the list of components associated with the current module.
	std::vector<FEModuleScriptInstance> ComponentsToUpdate = GetModuleScriptInstances(ModuleToUpdate);
	// Now we need to loop through the components and save script variables that was altered by user.
	CheckForAlteredVariables(ComponentsToUpdate);

	// Then we can deactivate module.
	if (!DeactivateNativeScriptModule(ModuleToUpdate))
	{
		LOG.Add("FENativeScriptSystem::ReloadDLL failed to deactivate module with ID: " + UNIQUE_ID.ToString(ModuleToUpdate->GetID()), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	// And activate it again.
	if (!ActivateNativeScriptModule(ModuleToUpdate))
	{
		LOG.Add("FENativeScriptSystem::ReloadDLL failed to activate module with ID: " + UNIQUE_ID.ToString(ModuleToUpdate->GetID()), "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		return false;
	}

	// Now we can restore the components and altered variables.
	bool bAtLeastOneComponentReinitialized = false;
	for (size_t i = 0; i < ComponentsToUpdate.size(); i++)
	{
		ComponentsToUpdate[i].Entity->AddComponent<FENativeScriptComponent>();
		if (InitializeScriptComponent(ComponentsToUpdate[i].Entity, ModuleToUpdate->GetID(), ComponentsToUpdate[i].ScriptName))
		{
			bAtLeastOneComponentReinitialized = true;

			for (size_t j = 0; j < ComponentsToUpdate[i].AlteredVariables.size(); j++)
			{
				FENativeScriptComponent& NativeScriptComponent = ComponentsToUpdate[i].Entity->GetComponent<FENativeScriptComponent>();
				NativeScriptComponent.SetVariableValue(ComponentsToUpdate[i].AlteredVariables[j].Name, ComponentsToUpdate[i].AlteredVariables[j].AlteredValue);
			}
		}
		else
		{
			LOG.Add("FENativeScriptSystem::ReloadDLL failed to restore component with script name: " + ComponentsToUpdate[i].ScriptName + " to entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
			ComponentsToUpdate[i].Entity->RemoveComponent<FENativeScriptComponent>();
		}
	}

	if (ComponentsToUpdate.empty())
		bAtLeastOneComponentReinitialized = true;

	// After all properly functioning components are updated, we should work on failed to load ones.
	std::vector<FEModuleScriptInstance> FailedToLoadComponentsToUpdate = GetFailedToLoadModuleScriptInstances(ModuleToUpdate);
	for (size_t i = 0; i < FailedToLoadComponentsToUpdate.size(); i++)
	{
		FENativeScriptComponent& FailedNativeScriptComponent = FailedToLoadComponentsToUpdate[i].Entity->GetComponent<FENativeScriptComponent>();
		if (FailedNativeScriptComponent.GetFailedToLoadData() != nullptr && FailedNativeScriptComponent.FailedToLoadData->GetModuleID() == ModuleToUpdate->GetID())
		{
			Json::Value RawData = FailedNativeScriptComponent.GetFailedToLoadData()->GetRawData();

			FailedToLoadComponentsToUpdate[i].Entity->RemoveComponent<FENativeScriptComponent>();
			NativeScriptComponentFromJson(FailedToLoadComponentsToUpdate[i].Entity, RawData);
			FENativeScriptComponent& NewNativeScriptComponent = FailedToLoadComponentsToUpdate[i].Entity->GetComponent<FENativeScriptComponent>();
			if (NewNativeScriptComponent.GetFailedToLoadData() != nullptr)
				LOG.Add("FENativeScriptSystem::ReloadDLL failed to reinitialize failed to load component with script name: " + FailedToLoadComponentsToUpdate[i].ScriptName + " to entity.", "FE_SCRIPT_SYSTEM", FE_LOG_ERROR);
		}
	}

	return bAtLeastOneComponentReinitialized;
}

bool FENativeScriptSystem::IsEqualScriptVariable(FEScriptVariableInfo& VariableInfo, std::any FirstScriptVariable, std::any SecondScriptVariable)
{
	if (VariableInfo.Type.find("vector<") != std::string::npos || VariableInfo.Type.find("std::vector<") != std::string::npos)
	{
		//return true;
		if (VariableInfo.Type.find("float>") != std::string::npos) return IsEqualArrayTType<float>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("int>") != std::string::npos) return IsEqualArrayTType<int>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("bool>") != std::string::npos) return IsEqualArrayTType<bool>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("std::string>") != std::string::npos) return IsEqualArrayTType<std::string>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("glm::vec2>") != std::string::npos) return IsEqualArrayTType<glm::vec2>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("glm::vec3>") != std::string::npos) return IsEqualArrayTType<glm::vec3>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("glm::vec4>") != std::string::npos) return IsEqualArrayTType<glm::vec4>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("glm::quat>") != std::string::npos) return IsEqualArrayTType<glm::quat>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type.find("FEPrefab*>") != std::string::npos) return IsEqualArrayTType<FEPrefab*>(FirstScriptVariable, SecondScriptVariable);
	}
	else
	{
		if (VariableInfo.Type == "int") return IsEqualTType<int>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "float") return IsEqualTType<float>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "double") return IsEqualTType<double>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "bool") return IsEqualTType<bool>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "glm::vec2") return IsEqualTType<glm::vec2>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "glm::vec3") return IsEqualTType<glm::vec3>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "glm::vec4") return IsEqualTType<glm::vec4>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "glm::quat") return IsEqualTType<glm::quat>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "std::string") return IsEqualTType<std::string>(FirstScriptVariable, SecondScriptVariable);
		else if (VariableInfo.Type == "FEPrefab*") return IsEqualTType<FEPrefab*>(FirstScriptVariable, SecondScriptVariable);
	}

	return false;
}

std::string FENativeScriptSystem::ConvertToCorrectScriptClassName(const std::string& Name) const
{
	std::string Result;
	for (const char Character : Name)
	{
		const bool bLetter = (Character >= 'a' && Character <= 'z') || (Character >= 'A' && Character <= 'Z') || Character == '_';
		const bool bDigit = Character >= '0' && Character <= '9';
		if (bLetter || bDigit)
			Result += Character;
	}

	if (!Result.empty() && Result[0] >= '0' && Result[0] <= '9')
		Result = "Script" + Result;

	return Result;
}