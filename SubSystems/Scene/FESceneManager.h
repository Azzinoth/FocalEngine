#pragma once

#include "FEScene.h"

namespace FocalEngine
{
	class FOCAL_ENGINE_API FESceneManager
	{
		friend class FERenderer;
		friend class FEngine;
		friend class FEEntity;
		friend class FEInstancedSystem;
	public:
		SINGLETON_PUBLIC_PART(FESceneManager)

		FEScene* GetSceneByID(const FEUUID& ID);
		FEScene* GetSceneByNodeID(const FEUUID& NodeID);
		FEScene* CreateScene(std::string Name = "", const FEUUID& ForceObjectID = FEUUID(), FESceneFlag Flags = FESceneFlag::None);
		Json::Value SaveSceneToJSON(FEScene* Scene, std::function<bool(FEEntity*)> Filter = nullptr);
		FEScene* LoadSceneFromJSON(Json::Value& Root, FESceneFlag Flags = FESceneFlag::None);
		std::vector<FEUUID> GetSceneIDList();
		std::vector<FEScene*> GetSceneByName(std::string Name);

		void DeleteScene(const FEUUID& ID);
		void DeleteScene(FEScene* Scene);

		void PrepareForResourceDeletion(const FEObject* Resource);

		FEScene* DuplicateScene(const FEUUID& ID, std::string NewSceneName = "", std::function<bool(FEEntity*)> Filter = nullptr, FESceneFlag Flags = FESceneFlag::None);
		FEScene* DuplicateScene(FEScene* SourceScene, std::string NewSceneName = "", std::function<bool(FEEntity*)> Filter = nullptr, FESceneFlag Flags = FESceneFlag::None);

		std::vector<FENaiveSceneGraphNode*> ImportSceneAsNode(FEScene* SourceScene, FEScene* TargetScene, FENaiveSceneGraphNode* TargetParent = nullptr, std::function<bool(FEEntity*)> Filter = nullptr);

		template<typename T>
		void RegisterOnComponentConstructCallback(std::function<void(FEEntity*)> Callback);
		template<typename T>
		void RegisterOnComponentDestroyCallback(std::function<void(FEEntity*, bool)> Callback);
		template<typename T>
		void RegisterOnComponentUpdateCallback(std::function<void(FEEntity*)> Callback);

		void Update();

		void Clear();

		std::vector<FEScene*> GetAllScenes();
		std::vector<FEScene*> GetScenesByFlagMask(FESceneFlag FlagMask);

		void RegisterAllComponentCallbacks(FEScene* Scene);
		void UnRegisterAllComponentCallbacks(FEScene* Scene);

		// Checks if two scene graph hierarchies are equivalent.
		// It will not check entities, only the hierarchy structure.
		bool AreSceneGraphHierarchiesEquivalent(FENaiveSceneGraphNode* FirstStaringNode, FENaiveSceneGraphNode* SecondStartingNode, bool bCheckNames = false);

		std::vector<FEEntity*> InstantiatePrefab(FEPrefab* Prefab, FEScene* Scene, bool bAddToSceneRoot = false);

		bool SetStartingScene(const FEUUID& SceneID);
		FEScene* GetStartingScene();
	private:
		SINGLETON_PRIVATE_PART(FESceneManager)

		std::unordered_map<FEUUID, FEScene*> Scenes;
		FEUUID StartingSceneID;

		template<typename T>
		static void OnComponentConstructWrapper(entt::registry& Registry, entt::entity EnTTEntity);
		std::unordered_map<std::type_index, std::function<void(FEEntity*)>> OnComponentConstructCallbacks;

		template<typename T>
		static void OnComponentDestroyWrapper(entt::registry& Registry, entt::entity EnTTEntity);
		std::unordered_map<std::type_index, std::function<void(FEEntity*, bool)>> OnComponentDestroyCallbacks;

		template<typename T>
		static void OnComponentUpdateWrapper(entt::registry& Registry, entt::entity EnTTEntity);
		std::unordered_map<std::type_index, std::function<void(FEEntity*)>> OnComponentUpdateCallbacks;
	};
#include "FESceneManager.inl"
}