#pragma once

#include"FEEntity.h"
#include "../ResourceManager/FEResourceManager.h"
#include "../ResourceManager/BaseResources/FELineCollection.h"
#include "FENaiveSceneGraph.h"
#include <typeindex>
#include "entt.hpp"

namespace FocalEngine
{
	enum class FESceneFlag : uint32_t
	{
		None = 0,
		Renderable = 1 << 0,
		Active = 1 << 1,
		EditorMode = 1 << 2,
		GameMode = 1 << 3,
		PrefabDescription = 1 << 4,
	};

	// Enable bitwise operations for FESceneFlag
	inline FESceneFlag operator|(FESceneFlag First, FESceneFlag Second)
	{
		return static_cast<FESceneFlag>(
			static_cast<std::underlying_type_t<FESceneFlag>>(First) |
			static_cast<std::underlying_type_t<FESceneFlag>>(Second)
		);
	}

	inline FESceneFlag& operator|=(FESceneFlag& First, FESceneFlag Second)
	{
		First = First | Second;
		return First;
	}

	inline FESceneFlag operator&(FESceneFlag First, FESceneFlag Second)
	{
		return static_cast<FESceneFlag>(
			static_cast<std::underlying_type_t<FESceneFlag>>(First) &
			static_cast<std::underlying_type_t<FESceneFlag>>(Second)
		);
	}

	inline FESceneFlag& operator&=(FESceneFlag& First, FESceneFlag Second)
	{
		First = First & Second;
		return First;
	}

	class FEScene : public FEObject
	{
		friend class FEEntity;
		friend class FENaiveSceneGraphNode;
		friend class FENaiveSceneGraph;
		friend class FESceneManager;
		friend class FEInstancedSystem;
		friend class FERenderer;
		friend class FEngine;
		friend class FETransformSystem;
		friend class FEPluginManager;
	public:
		FEScene();

		void SetFlag(FESceneFlag Flag, bool bNewValue);
		bool HasFlag(FESceneFlag Flag) const;

		// Entity Management
		FEEntity* GetEntity(const FEUUID& ID);
		std::vector<FEUUID> GetEntityIDList();
		std::vector<FEEntity*> GetEntityByName(std::string Name);
		std::vector<FEEntity*> GetEntityByTagComponent(std::string Tag);
		template<typename T> std::vector<FEUUID> GetEntityIDListWithComponent();
		template<typename T> std::vector<FEEntity*> GetEntityListWithComponent();

		FEEntity* CreateEntity(std::string Name = "", const FEUUID& ForceObjectID = FEUUID());
		FEEntity* CreateEntityOrphan(std::string Name = "", const FEUUID& ForceObjectID = FEUUID());
		FEEntity* CreateEntityFromJson(const Json::Value& Root);
		
		FEEntity* DuplicateEntity(const FEUUID& ID, std::string NewEntityName = "");
		FEEntity* DuplicateEntity(FEEntity* SourceEntity, std::string NewEntityName = "");
		FEEntity* ImportEntity(FEEntity* EntityFromDifferentScene, FENaiveSceneGraphNode* TargetParent = nullptr, std::function<bool(FEEntity*)> Filter = nullptr);
		void DeleteEntity(const FEUUID& ID);
		void DeleteEntity(FEEntity* Entity);

		FEAABB GetEntityAABB(const FEUUID& ID);
		FEAABB GetEntityAABB(FEEntity* Entity, bool bLocalAABB = false);
		FEAABB GetSceneAABB(std::function<bool(FEEntity*)> Filter = nullptr);

		// Asset Management
		std::vector<FEObject*> ImportAsset(std::string FileName);

		// Scene Management
		void PrepareForResourceDeletion(const FEObject* Resource);
		void PrepareForGameModelDeletion(const FEGameModel* GameModel);
		void PrepareForPrefabDeletion(const FEPrefab* Prefab);
		void PrepareForParticleEffectDeletion(const FEParticleEffect* ParticleEffect);
		void PrepareForTextureDeletion(const FETexture* Texture);
		bool IsUsingMaterial(const FEUUID& MaterialID);
		void Clear();
		void Update();

		FENaiveSceneGraph SceneGraph;
	private:
		~FEScene();

		FESceneFlag Flags = FESceneFlag::None;

		// Internal Entity Management
		FEEntity* GetEntityByEnTT(entt::entity ID);
		void ClearEntityRecords(const FEUUID& EntityID, entt::entity EnttEntity);
		FEEntity* CreateEntityInternal(std::string Name = "", const FEUUID& ForceObjectID = FEUUID());
		FEEntity* DuplicateEntityInternal(FEEntity* SourceEntity, std::string NewEntityName = "");

		// Asset Loading
		std::vector<FEObject*> LoadGLTF(std::string FileName);
		std::vector<FEObject*> AddGLTFNodeToSceneGraph(const FEGLTFLoader& GLTF, const GLTFNode& Node, const std::unordered_map<int, std::vector<FEGameModel*>>& GLTFMeshesToGameModelMap, const FEUUID& ParentID);

		// Data Members
		entt::registry Registry;
		bool bIsSceneClearing = false;
		std::unordered_map<entt::entity, FEEntity*> EnttToEntity;
		std::unordered_map<FEUUID, FEEntity*> EntityMap;
	};
#include "FEScene.inl"
}