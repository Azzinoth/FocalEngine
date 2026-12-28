#pragma once

#include "../Core/FECoreIncludes.h"
#include "../Core/Geometry/FEGeometry.h"

namespace FocalEngine
{
	struct MaterialRecord
	{
		std::string Name = "";

		std::string AlbedoMapFile = "";
		std::string SpecularMapFile = "";
		std::string SpecularHighlightMapFile = "";
		std::string AlphaMapFile = "";
		std::string NormalMapFile = "";
		std::string BumpMapFile = "";
		std::string DisplacementMapFile = "";
		std::string StencilDecalMapFile = "";

		unsigned int MinVertexIndex = INT_MAX;
		unsigned int MaxVertexIndex = 0;

		unsigned int MinTextureIndex = INT_MAX;
		unsigned int MaxTextureIndex = 0;

		unsigned int MinNormalIndex = INT_MAX;
		unsigned int MaxNormalIndex = 0;

		unsigned int FacesSeenBefore = 0;
		unsigned int FaceCount = 0;
	};

	struct FERawOBJData
	{
		std::vector<glm::vec3> RawVertexCoordinates;
		std::vector<glm::dvec3> RawVertexCoordinatesDoublePrecision;
		std::vector<glm::vec3> RawVertexColors;
		std::vector<glm::vec2> RawTextureCoordinates;
		std::vector<glm::vec3> RawNormalCoordinates;
		std::vector<int> RawIndices;

		// final vertex coordinates with double precision
		std::vector<double> DVerC;
		// final vertex coordinates
		std::vector<float> FVerC;
		// final colors
		std::vector<float> FColorsC;
		// final texture coordinates
		std::vector<float> FTexC;
		// final normal coordinates
		std::vector<float> FNorC;
		// final tangent coordinates
		std::vector<float> FTanC;
		// final indices
		std::vector<int> FInd;
		// material records
		std::vector<MaterialRecord> MaterialRecords;
		std::vector<float> MaterialIDs;

		// Used for saving
		std::vector<int> NormalIndices;
		std::vector<int> UVIndices;

		void ClearRawData();
	};

	class FEObjLoader
	{
		friend class FEResourceManager;
	public:
		SINGLETON_PUBLIC_PART(FEObjLoader)

		void ForceOneMesh(bool NewValue);
		bool IsForcingOneMesh();

		void ForcePositionNormalization(bool NewValue);
		bool IsForcingPositionNormalization();

		void UseDoublePrecisionForReadingCoordinates(bool NewValue);
		bool IsUsingDoublePrecisionForReadingCoordinates();

		void DoubleVertexOnSeams(bool NewValue);
		bool IsDoubleVertexOnSeams();

		void ReadFile(const char* FileName);

		// Use to get raw data from the loaded file.
		// Recommended only if you know what you are doing.
		std::vector<FERawOBJData*>* GetLoadedObjects();
		void ClearLoadedObjects();

		bool SaveToOBJ(const char* FileName, FERawOBJData* Data);
		
		glm::dvec3 GetLastAppliedShift() const;
	private:
		SINGLETON_PRIVATE_PART(FEObjLoader)
			
		std::vector<FERawOBJData*> LoadedObjects;

		bool bForceOneMesh = false;
		bool bForcePositionNormalization = false;
		bool bUseDoublePrecisionForReadingCoordinates = false;
		bool bDoubleVertexOnSeams = true;
		bool bHaveColors = false;
		bool bHaveTextureCoord = false;
		bool bHaveNormalCoord = false;
		int MissingTextureCoordinateCount = 0;

		std::string CurrentFilePath = "";
		std::string MaterialFileName = "";
		FERawOBJData* CurrentMaterialObject = nullptr;
		void ReadMaterialFile(const char* OriginalOBJFile);
		void ReadMaterialLine(std::stringstream& LineStream);
		bool CheckCurrentMaterialObject();

		struct TextReadingState
		{
			bool bHaveColors = false;
			bool bHaveTextureCoord = false;
			bool bHaveNormalCoord = false;
			int MissingTextureCoordinateCount = 0;
			std::string MaterialFileName = "";
		};

		void ReadLine(const char* LineBegin, const char* LineEnd, FERawOBJData* Data, TextReadingState& State);
		void ReadLines(const char* TextBegin, const char* TextEnd, FERawOBJData* Data, TextReadingState& State);
		void ReadLinesInSeveralThreads(const char* TextBegin, const char* TextEnd, FERawOBJData* Data, TextReadingState& State);
		void FillMaterialIDs(FERawOBJData* Data);
		void ProcessRawData(FERawOBJData* Data);

		void CalculateNormals(FERawOBJData* Data);
		void CalculateTangents(FERawOBJData* Data);

		void NormalizeVertexPositions(FERawOBJData* Data);
		void NormalizeVertexPositionsDoublePrecision(FERawOBJData* Data);

		struct VertexThatNeedDoubling
		{
			VertexThatNeedDoubling(const int IndexInArray, const int ActualIndex, const int TextureCoordinateIndex, const int NormalIndex) : IndexInArray(IndexInArray),
																															  ActualIndex(ActualIndex), TextureCoordinateIndex(TextureCoordinateIndex), NormalIndex(NormalIndex), bWasDone(false) {};

			int IndexInArray;
			int ActualIndex;
			int TextureCoordinateIndex;
			int NormalIndex;
			bool bWasDone;

			friend bool operator==(const VertexThatNeedDoubling& Lhs, const VertexThatNeedDoubling& Rhs)
			{
				return Lhs.ActualIndex == Rhs.ActualIndex && Lhs.IndexInArray == Rhs.IndexInArray && Lhs.TextureCoordinateIndex == Rhs.TextureCoordinateIndex && Lhs.NormalIndex == Rhs.NormalIndex;
			}
		};

		glm::dvec3 LastAppliedShift = glm::dvec3(0.0);
	};
}