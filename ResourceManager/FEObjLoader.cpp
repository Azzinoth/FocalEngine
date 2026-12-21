#include "FEObjLoader.h"
#include <charconv>
using namespace FocalEngine;

void FERawOBJData::ClearRawData()
{
	RawVertexCoordinates = std::vector<glm::vec3>();
	RawVertexCoordinatesDoublePrecision = std::vector<glm::dvec3>();
	RawVertexColors = std::vector<glm::vec3>();
	RawTextureCoordinates = std::vector<glm::vec2>();
	RawNormalCoordinates = std::vector<glm::vec3>();
	RawIndices = std::vector<int>();
}

FEObjLoader::FEObjLoader()
{
	
}

FEObjLoader::~FEObjLoader()
{

}

// Same characters as std::isspace in the default locale.
static bool IsWhitespace(const char Character)
{
	return Character == ' ' || (Character >= '\t' && Character <= '\r');
}

// Returns next part of the line that is separated by whitespace, empty if there is none.
static std::string_view GetNextToken(const char*& Position, const char* LineEnd)
{
	while (Position < LineEnd && IsWhitespace(*Position))
		Position++;

	const char* TokenBegin = Position;
	while (Position < LineEnd && !IsWhitespace(*Position))
		Position++;

	return std::string_view(TokenBegin, static_cast<size_t>(Position - TokenBegin));
}

template <typename NumberType>
static NumberType ToNumber(std::string_view Text)
{
	NumberType Result = 0;
	if (!Text.empty() && Text[0] == '+')
		Text.remove_prefix(1);

	std::from_chars(Text.data(), Text.data() + Text.size(), Result);
	return Result;
}

void FEObjLoader::ReadLine(const char* LineBegin, const char* LineEnd, FERawOBJData* Data, TextReadingState& State)
{
	const char* Position = LineBegin;
	std::string CurrentLine(GetNextToken(Position, LineEnd));
	// To lower case
	std::transform(CurrentLine.begin(), CurrentLine.end(), CurrentLine.begin(), [](const unsigned char C) { return std::tolower(C); });

	// if it is comment or object declaration or other not relevant info
	if (CurrentLine.empty() || CurrentLine[0] == '#' || CurrentLine[0] == 'o')
	{
		// get to the next line
		return;
	}

	// if this line contains vertex coordinates
	if (CurrentLine[0] == 'v' && CurrentLine.size() == 1)
	{
		glm::dvec3 NewVec;
		for (int i = 0; i <= 2; i++)
			NewVec[i] = ToNumber<double>(GetNextToken(Position, LineEnd));

		if (bUseDoublePrecisionForReadingCoordinates)
		{
			Data->RawVertexCoordinatesDoublePrecision.push_back(NewVec);
		}
		else
		{
			Data->RawVertexCoordinates.push_back(glm::vec3(NewVec));
		}

		// File could contain RGB.
		if (Position < LineEnd)
		{
			for (int i = 0; i <= 2; i++)
			{
				const std::string_view ColorToken = GetNextToken(Position, LineEnd);
				if (ColorToken.empty())
					break;

				NewVec[i] = ToNumber<float>(ColorToken);
				State.bHaveColors = true;
			}

			Data->RawVertexColors.push_back(NewVec);
		}
	}
	// if this line contains vertex texture coordinates
	else if (CurrentLine[0] == 'v' && CurrentLine.size() == 2 && CurrentLine[1] == 't')
	{
		State.bHaveTextureCoord = true;

		glm::vec2 NewVec;
		for (int i = 0; i <= 1; i++)
			NewVec[i] = ToNumber<float>(GetNextToken(Position, LineEnd));

		Data->RawTextureCoordinates.push_back(NewVec);
	}
	// if this line contains vertex texture coordinates
	else if (CurrentLine[0] == 'v' && CurrentLine.size() == 2 && CurrentLine[1] == 'n')
	{
		State.bHaveNormalCoord = true;

		glm::vec3 NewVector;
		for (int i = 0; i <= 2; i++)
			NewVector[i] = ToNumber<float>(GetNextToken(Position, LineEnd));
		
		glm::vec3 NormalizedVector = glm::normalize(NewVector);

		if (isnan(NormalizedVector.x) || isnan(NormalizedVector.y) || isnan(NormalizedVector.z))
			NormalizedVector = glm::vec3(0.0f);

		Data->RawNormalCoordinates.push_back(NormalizedVector);
	}
	// if this line contains indices
	else if (CurrentLine[0] == 'f' && CurrentLine.size() == 1)
	{
		for (int i = 0; i <= 2; i++)
		{
			const std::string_view FaceVertex = GetNextToken(Position, LineEnd);

			int Iterations = 0;
			size_t IndexBegin = 0;
			while (IndexBegin < FaceVertex.size())
			{
				size_t IndexEnd = FaceVertex.find('/', IndexBegin);
				if (IndexEnd == std::string_view::npos)
					IndexEnd = FaceVertex.size();

				if (IndexEnd != IndexBegin)
				{
					Data->RawIndices.push_back(ToNumber<int>(FaceVertex.substr(IndexBegin, IndexEnd - IndexBegin)));
				}
				else
				{
					// Texture coordinates are optional.
					if (State.bHaveTextureCoord && Iterations == 1)
					{
						// It is not proper fix!
						Data->RawIndices.push_back(1);
					}
					else
					{
						State.MissingTextureCoordinateCount++;
					}
				}

				if (!Data->MaterialRecords.empty())
				{
					if (Iterations == 0)
					{
						if (Data->MaterialRecords.back().MinVertexIndex > static_cast<unsigned int>(Data->RawIndices.back()))
							Data->MaterialRecords.back().MinVertexIndex = static_cast<unsigned int>(Data->RawIndices.back());

						if (Data->MaterialRecords.back().MaxVertexIndex < static_cast<unsigned int>(Data->RawIndices.back()))
							Data->MaterialRecords.back().MaxVertexIndex = static_cast<unsigned int>(Data->RawIndices.back());
					}
					else if (Iterations == 1)
					{
						if (Data->MaterialRecords.back().MinTextureIndex > static_cast<unsigned int>(Data->RawIndices.back()))
							Data->MaterialRecords.back().MinTextureIndex = static_cast<unsigned int>(Data->RawIndices.back());

						if (Data->MaterialRecords.back().MaxTextureIndex < static_cast<unsigned int>(Data->RawIndices.back()))
							Data->MaterialRecords.back().MaxTextureIndex = static_cast<unsigned int>(Data->RawIndices.back());
					}
					else if (Iterations == 2)
					{
						if (Data->MaterialRecords.back().MinNormalIndex > static_cast<unsigned int>(Data->RawIndices.back()))
							Data->MaterialRecords.back().MinNormalIndex = static_cast<unsigned int>(Data->RawIndices.back());

						if (Data->MaterialRecords.back().MaxNormalIndex < static_cast<unsigned int>(Data->RawIndices.back()))
							Data->MaterialRecords.back().MaxNormalIndex = static_cast<unsigned int>(Data->RawIndices.back());
					}

					Data->MaterialRecords.back().FaceCount++;
				}
				
				IndexBegin = IndexEnd + 1;
				Iterations++;
			}
		}
	}
	// if this line contains new material declaration
	else if (CurrentLine.find("usemtl") != std::string::npos)
	{
		Data->MaterialRecords.push_back(MaterialRecord());
		if (Data->MaterialRecords.size() > 1)
			Data->MaterialRecords.back().FacesSeenBefore = Data->MaterialRecords[Data->MaterialRecords.size() - 2].FacesSeenBefore + Data->MaterialRecords[Data->MaterialRecords.size() - 2].FaceCount;
		
		Data->MaterialRecords.back().Name = GetNextToken(Position, LineEnd);
	}
	// file with materials data
	else if (CurrentLine.find("mtllib") != std::string::npos)
	{
		const std::string_view FileNameToken = GetNextToken(Position, LineEnd);
		if (!FileNameToken.empty())
			State.MaterialFileName = FileNameToken;
	}
}

void FEObjLoader::ReadLines(const char* TextBegin, const char* TextEnd, FERawOBJData* Data, TextReadingState& State)
{
	const char* LineBegin = TextBegin;
	while (LineBegin < TextEnd)
	{
		const char* LineEnd = static_cast<const char*>(std::memchr(LineBegin, '\n', static_cast<size_t>(TextEnd - LineBegin)));
		if (LineEnd == nullptr)
			LineEnd = TextEnd;

		ReadLine(LineBegin, LineEnd, Data, State);
		LineBegin = LineEnd + 1;
	}
}

void FEObjLoader::ReadLinesInSeveralThreads(const char* TextBegin, const char* TextEnd, FERawOBJData* Data, TextReadingState& State)
{
	const size_t TextSize = static_cast<size_t>(TextEnd - TextBegin);
	const size_t MinimalPartSize = 1024 * 1024;
	const size_t MaximalPartCount = THREAD_POOL.GetLogicalCoreCount();
	const size_t PartCount = std::max<size_t>(1, std::min(MaximalPartCount, TextSize / MinimalPartSize));
	if (PartCount == 1)
	{
		ReadLines(TextBegin, TextEnd, Data, State);
		return;
	}

	struct TextPart
	{
		const char* Begin = nullptr;
		const char* End = nullptr;
		bool bHadTextureCoordAtStart = false;
		FERawOBJData Data;
		TextReadingState State;
	};

	std::vector<TextPart> Parts(PartCount);
	const char* PartBegin = TextBegin;
	for (size_t i = 0; i < PartCount; i++)
	{
		const char* PartEnd = TextEnd;
		if (i + 1 < PartCount)
		{
			PartEnd = std::max(PartBegin, TextBegin + TextSize * (i + 1) / PartCount);
			const char* LineEnd = static_cast<const char*>(std::memchr(PartEnd, '\n', static_cast<size_t>(TextEnd - PartEnd)));
			PartEnd = LineEnd == nullptr ? TextEnd : LineEnd + 1;
		}

		Parts[i].Begin = PartBegin;
		Parts[i].End = PartEnd;
		PartBegin = PartEnd;
	}

	std::vector<FEUUID> ThreadIDs;
	for (size_t i = 0; i < PartCount; i++)
	{
		Parts[i].bHadTextureCoordAtStart = State.bHaveTextureCoord;
		Parts[i].State.bHaveTextureCoord = State.bHaveTextureCoord;
		// First material record of a part collects faces that are before the first material declaration of the part.
		Parts[i].Data.MaterialRecords.push_back(MaterialRecord());

		ThreadIDs.push_back(THREAD_POOL.CreateLightThread());
		THREAD_POOL.ExecuteLightThread(ThreadIDs.back(), [this, &Parts, i]() {
			ReadLines(Parts[i].Begin, Parts[i].End, &Parts[i].Data, Parts[i].State);
		});
	}

	for (size_t i = 0; i < ThreadIDs.size(); i++)
	{
		THREAD_POOL.WaitForLightThread(ThreadIDs[i]);
		THREAD_POOL.RemoveLightThread(ThreadIDs[i]);
	}

	for (size_t i = 0; i < PartCount; i++)
	{
		TextPart& Part = Parts[i];
		// Face without texture coordinate index is read differently after the first texture coordinate, part that did not know about texture coordinates of previous parts is read again.
		if (State.bHaveTextureCoord && !Part.bHadTextureCoordAtStart && Part.State.MissingTextureCoordinateCount > 0)
		{
			Part.Data = FERawOBJData();
			Part.Data.MaterialRecords.push_back(MaterialRecord());
			Part.State = TextReadingState();
			Part.State.bHaveTextureCoord = true;
			ReadLines(Part.Begin, Part.End, &Part.Data, Part.State);
		}

		Data->RawVertexCoordinates.insert(Data->RawVertexCoordinates.end(), Part.Data.RawVertexCoordinates.begin(), Part.Data.RawVertexCoordinates.end());
		Data->RawVertexCoordinatesDoublePrecision.insert(Data->RawVertexCoordinatesDoublePrecision.end(), Part.Data.RawVertexCoordinatesDoublePrecision.begin(), Part.Data.RawVertexCoordinatesDoublePrecision.end());
		Data->RawVertexColors.insert(Data->RawVertexColors.end(), Part.Data.RawVertexColors.begin(), Part.Data.RawVertexColors.end());
		Data->RawTextureCoordinates.insert(Data->RawTextureCoordinates.end(), Part.Data.RawTextureCoordinates.begin(), Part.Data.RawTextureCoordinates.end());
		Data->RawNormalCoordinates.insert(Data->RawNormalCoordinates.end(), Part.Data.RawNormalCoordinates.begin(), Part.Data.RawNormalCoordinates.end());
		Data->RawIndices.insert(Data->RawIndices.end(), Part.Data.RawIndices.begin(), Part.Data.RawIndices.end());

		// Faces before the first material declaration of the part belong to the last material of previous parts.
		if (!Data->MaterialRecords.empty())
		{
			MaterialRecord& LastMaterial = Data->MaterialRecords.back();
			const MaterialRecord& FacesBeforeFirstMaterialOfPart = Part.Data.MaterialRecords[0];
			LastMaterial.MinVertexIndex = std::min(LastMaterial.MinVertexIndex, FacesBeforeFirstMaterialOfPart.MinVertexIndex);
			LastMaterial.MaxVertexIndex = std::max(LastMaterial.MaxVertexIndex, FacesBeforeFirstMaterialOfPart.MaxVertexIndex);
			LastMaterial.MinTextureIndex = std::min(LastMaterial.MinTextureIndex, FacesBeforeFirstMaterialOfPart.MinTextureIndex);
			LastMaterial.MaxTextureIndex = std::max(LastMaterial.MaxTextureIndex, FacesBeforeFirstMaterialOfPart.MaxTextureIndex);
			LastMaterial.MinNormalIndex = std::min(LastMaterial.MinNormalIndex, FacesBeforeFirstMaterialOfPart.MinNormalIndex);
			LastMaterial.MaxNormalIndex = std::max(LastMaterial.MaxNormalIndex, FacesBeforeFirstMaterialOfPart.MaxNormalIndex);
			LastMaterial.FaceCount += FacesBeforeFirstMaterialOfPart.FaceCount;
		}

		for (size_t j = 1; j < Part.Data.MaterialRecords.size(); j++)
		{
			Data->MaterialRecords.push_back(Part.Data.MaterialRecords[j]);
			Data->MaterialRecords.back().FacesSeenBefore = 0;
			if (Data->MaterialRecords.size() > 1)
				Data->MaterialRecords.back().FacesSeenBefore = Data->MaterialRecords[Data->MaterialRecords.size() - 2].FacesSeenBefore + Data->MaterialRecords[Data->MaterialRecords.size() - 2].FaceCount;
		}

		State.bHaveColors = State.bHaveColors || Part.State.bHaveColors;
		State.bHaveTextureCoord = State.bHaveTextureCoord || Part.State.bHaveTextureCoord;
		State.bHaveNormalCoord = State.bHaveNormalCoord || Part.State.bHaveNormalCoord;
		State.MissingTextureCoordinateCount += Part.State.MissingTextureCoordinateCount;
		if (!Part.State.MaterialFileName.empty())
			State.MaterialFileName = Part.State.MaterialFileName;
	}
}

void FEObjLoader::ClearLoadedObjects()
{
	for (size_t i = 0; i < LoadedObjects.size(); i++)
	{
		delete LoadedObjects[i];
	}
	LoadedObjects.clear();
}

void FEObjLoader::ReadFile(const char* FileName)
{
	bHaveColors = false;
	bHaveTextureCoord = false;
	bHaveNormalCoord = false;
	MissingTextureCoordinateCount = 0;
	CurrentFilePath = FileName;
	MaterialFileName = "";
	CurrentMaterialObject = nullptr;
	ClearLoadedObjects();
	LoadedObjects.push_back(new FERawOBJData());

	if (FileName == nullptr)
	{
		LOG.Add(std::string("No file name in function FEObjLoader::ReadFile."), "FE_LOG_LOADING", FE_LOG_ERROR);
		return;
	}

	// File is read in blocks, text of whole file is never in memory. Next block is read from the file while lines of the current one are processed.
	// Unfinished line at the end of a block is carried to the next one.
	std::ifstream File(FileName, std::ios::binary);
	const size_t BlockSize = 64 * 1024 * 1024;
	TextReadingState State;
	std::string Block;
	std::string NextBlock;
	Block.resize(BlockSize);
	File.read(Block.data(), static_cast<std::streamsize>(BlockSize));
	size_t BlockEnd = static_cast<size_t>(File.gcount());
	size_t UnfinishedLineSize = 0;
	while (true)
	{
		const bool bFileHasMoreText = static_cast<bool>(File);
		// Last line of the file could be without newline.
		size_t CompleteLinesEnd = BlockEnd;
		if (bFileHasMoreText)
		{
			while (CompleteLinesEnd > UnfinishedLineSize && Block[CompleteLinesEnd - 1] != '\n')
				CompleteLinesEnd--;

			if (CompleteLinesEnd == UnfinishedLineSize)
				CompleteLinesEnd = 0;
		}

		UnfinishedLineSize = BlockEnd - CompleteLinesEnd;

		size_t NextBlockEnd = 0;
		FEUUID FileReadingThreadID;
		if (bFileHasMoreText)
		{
			NextBlock.resize(UnfinishedLineSize + BlockSize);
			std::memcpy(NextBlock.data(), Block.data() + CompleteLinesEnd, UnfinishedLineSize);
			FileReadingThreadID = THREAD_POOL.CreateLightThread();
			THREAD_POOL.ExecuteLightThread(FileReadingThreadID, [&]() {
				File.read(NextBlock.data() + UnfinishedLineSize, static_cast<std::streamsize>(BlockSize));
				NextBlockEnd = UnfinishedLineSize + static_cast<size_t>(File.gcount());
			});
		}

		ReadLinesInSeveralThreads(Block.data(), Block.data() + CompleteLinesEnd, LoadedObjects.back(), State);

		if (!bFileHasMoreText)
			break;

		THREAD_POOL.WaitForLightThread(FileReadingThreadID);
		THREAD_POOL.RemoveLightThread(FileReadingThreadID);
		std::swap(Block, NextBlock);
		BlockEnd = NextBlockEnd;
	}

	bHaveColors = State.bHaveColors;
	bHaveTextureCoord = State.bHaveTextureCoord;
	bHaveNormalCoord = State.bHaveNormalCoord;
	MissingTextureCoordinateCount = State.MissingTextureCoordinateCount;
	MaterialFileName = State.MaterialFileName;

	Block = std::string();
	NextBlock = std::string();
	if (MissingTextureCoordinateCount > 0)
		LOG.Add("Texture coordinates were absent in " + std::to_string(MissingTextureCoordinateCount) + " face vertex descriptions in file " + CurrentFilePath + " in function FEObjLoader::ReadFile.", "FE_LOG_LOADING", FE_LOG_WARNING);

	if (!bForceOneMesh)
	{
		// Each material should be represented by different FERawOBJData
		std::vector<FERawOBJData*> ObjectsPerMaterialList;
		for (size_t i = 0; i < LoadedObjects.size(); i++)
		{
			for (size_t j = 0; j < LoadedObjects[i]->MaterialRecords.size(); j++)
			{
				FERawOBJData* TemporaryObject = new FERawOBJData();
				TemporaryObject->MaterialRecords.push_back(MaterialRecord(LoadedObjects[i]->MaterialRecords[j]));

				size_t StartIndex = LoadedObjects[i]->MaterialRecords[j].MinVertexIndex - 1;
				size_t EndIndex = LoadedObjects[i]->MaterialRecords[j].MaxVertexIndex;
				for (size_t k = StartIndex; k < EndIndex; k++)
				{
					TemporaryObject->RawVertexCoordinates.push_back(LoadedObjects[i]->RawVertexCoordinates[k]);
				}

				for (size_t k = StartIndex; k < EndIndex; k++)
				{
					TemporaryObject->RawVertexCoordinatesDoublePrecision.push_back(LoadedObjects[i]->RawVertexCoordinatesDoublePrecision[k]);
				}

				StartIndex = LoadedObjects[i]->MaterialRecords[j].MinTextureIndex - 1;
				EndIndex = LoadedObjects[i]->MaterialRecords[j].MaxTextureIndex;
				for (size_t k = StartIndex; k < EndIndex; k++)
				{
					TemporaryObject->RawTextureCoordinates.push_back(LoadedObjects[i]->RawTextureCoordinates[k]);
				}

				StartIndex = LoadedObjects[i]->MaterialRecords[j].MinNormalIndex - 1;
				EndIndex = LoadedObjects[i]->MaterialRecords[j].MaxNormalIndex;
				for (size_t k = StartIndex; k < EndIndex; k++)
				{
					TemporaryObject->RawNormalCoordinates.push_back(LoadedObjects[i]->RawNormalCoordinates[k]);
				}

				StartIndex = LoadedObjects[i]->MaterialRecords[j].FacesSeenBefore;
				EndIndex = StartIndex + LoadedObjects[i]->MaterialRecords[j].FaceCount;
				for (size_t k = StartIndex; k < EndIndex; k += 3)
				{
					TemporaryObject->RawIndices.push_back(LoadedObjects[i]->RawIndices[k] - LoadedObjects[i]->MaterialRecords[j].MinVertexIndex + 1);
					TemporaryObject->RawIndices.push_back(LoadedObjects[i]->RawIndices[k + 1] - LoadedObjects[i]->MaterialRecords[j].MinTextureIndex + 1);
					TemporaryObject->RawIndices.push_back(LoadedObjects[i]->RawIndices[k + 2] - LoadedObjects[i]->MaterialRecords[j].MinNormalIndex + 1);
				}

				ObjectsPerMaterialList.push_back(TemporaryObject);
			}

			if (LoadedObjects[i]->MaterialRecords.empty())
				ObjectsPerMaterialList.push_back(new FERawOBJData(*LoadedObjects[i]));
		}

		for (size_t i = 0; i < LoadedObjects.size(); i++)
		{
			delete LoadedObjects[i];
		}
		LoadedObjects.clear();
		LoadedObjects = ObjectsPerMaterialList;
	}

	ReadMaterialFile(FileName);

	for (size_t i = 0; i < LoadedObjects.size(); i++)
	{
		ProcessRawData(LoadedObjects[i]);
	}
}

void FEObjLoader::CalculateNormals(FERawOBJData* Data)
{
	std::vector<glm::dvec3> TrianglePoints;
	TrianglePoints.resize(3);

	std::vector<int> Indices;
	for (size_t i = 0; i < Data->FInd.size(); i++)
	{
		Indices.push_back(Data->FInd[i]);
	}

	if (bUseDoublePrecisionForReadingCoordinates)
	{
		GEOMETRY.CalculateNormals(Data->FInd, Data->DVerC, Data->FNorC);
	}
	else
	{
		std::vector<double> DoubleVertices;
		for (size_t i = 0; i < Data->FVerC.size(); i++)
		{
			DoubleVertices.push_back(Data->FVerC[i]);
		}

		GEOMETRY.CalculateNormals(Data->FInd, DoubleVertices, Data->FNorC);
	}
}

void FEObjLoader::CalculateTangents(FERawOBJData* Data)
{
	std::vector<int> Indices;
	for (size_t i = 0; i < Data->FInd.size(); i++)
	{
		Indices.push_back(Data->FInd[i]);
	}

	if (bUseDoublePrecisionForReadingCoordinates)
	{
		GEOMETRY.CalculateTangents(Data->FInd, Data->DVerC, Data->FTexC, Data->FNorC, Data->FTanC);
	}
	else
	{
		std::vector<double> DoubleVertices;
		for (size_t i = 0; i < Data->FVerC.size(); i++)
		{
			DoubleVertices.push_back(Data->FVerC[i]);
		}

		GEOMETRY.CalculateTangents(Data->FInd, DoubleVertices, Data->FTexC, Data->FNorC, Data->FTanC);
	}
}

void FEObjLoader::NormalizeVertexPositions(FERawOBJData* Data)
{
	float MinX = std::numeric_limits<float>::max();
	float MaxX = -std::numeric_limits<float>::max();
	float MinY = std::numeric_limits<float>::max();
	float MaxY = -std::numeric_limits<float>::max();
	float MinZ = std::numeric_limits<float>::max();
	float MaxZ = -std::numeric_limits<float>::max();

	for (size_t i = 0; i < Data->RawVertexCoordinates.size(); i++)
	{
		if (MinX > Data->RawVertexCoordinates[i].x)
			MinX = Data->RawVertexCoordinates[i].x;

		if (MaxX < Data->RawVertexCoordinates[i].x)
			MaxX = Data->RawVertexCoordinates[i].x;

		if (MinY > Data->RawVertexCoordinates[i].y)
			MinY = Data->RawVertexCoordinates[i].y;

		if (MaxY < Data->RawVertexCoordinates[i].y)
			MaxY = Data->RawVertexCoordinates[i].y;

		if (MinZ > Data->RawVertexCoordinates[i].z)
			MinZ = Data->RawVertexCoordinates[i].z;

		if (MaxZ < Data->RawVertexCoordinates[i].z)
			MaxZ = Data->RawVertexCoordinates[i].z;
	}

	float RangeX = abs(MaxX - MinX);
	float RangeY = abs(MaxY - MinY);
	float RangeZ = abs(MaxZ - MinZ);

	float MinRange = std::min(std::min(RangeX, RangeY), RangeZ);
	float ScaleFactor = 1.0f;

	if (MinRange < 1.0f)
	{
		ScaleFactor = 1.0f / MinRange;
	}

	glm::vec3 ShiftToApply(-MinX, -MinY, -MinZ);
	for (size_t i = 0; i < Data->RawVertexCoordinates.size(); i++)
	{
		Data->RawVertexCoordinates[i] -= ShiftToApply;
		Data->RawVertexCoordinates[i] *= ScaleFactor;
	}

	LastAppliedShift = ShiftToApply;
}

void FEObjLoader::NormalizeVertexPositionsDoublePrecision(FERawOBJData* Data)
{
	double MinX = std::numeric_limits<double>::max();
	double MaxX = -std::numeric_limits<double>::max();
	double MinY = std::numeric_limits<double>::max();
	double MaxY = -std::numeric_limits<double>::max();
	double MinZ = std::numeric_limits<double>::max();
	double MaxZ = -std::numeric_limits<double>::max();

	for (size_t i = 0; i < Data->RawVertexCoordinatesDoublePrecision.size(); i++)
	{
		if (MinX > Data->RawVertexCoordinatesDoublePrecision[i].x)
			MinX = Data->RawVertexCoordinatesDoublePrecision[i].x;

		if (MaxX < Data->RawVertexCoordinatesDoublePrecision[i].x)
			MaxX = Data->RawVertexCoordinatesDoublePrecision[i].x;

		if (MinY > Data->RawVertexCoordinatesDoublePrecision[i].y)
			MinY = Data->RawVertexCoordinatesDoublePrecision[i].y;

		if (MaxY < Data->RawVertexCoordinatesDoublePrecision[i].y)
			MaxY = Data->RawVertexCoordinatesDoublePrecision[i].y;

		if (MinZ > Data->RawVertexCoordinatesDoublePrecision[i].z)
			MinZ = Data->RawVertexCoordinatesDoublePrecision[i].z;

		if (MaxZ < Data->RawVertexCoordinatesDoublePrecision[i].z)
			MaxZ = Data->RawVertexCoordinatesDoublePrecision[i].z;
	}

	double RangeX = abs(MaxX - MinX);
	double RangeY = abs(MaxY - MinY);
	double RangeZ = abs(MaxZ - MinZ);

	double MinRange = std::min(std::min(RangeX, RangeY), RangeZ);
	glm::dvec3 ShiftToApply((MinX + MaxX) / 2.0, (MinY + MaxY) / 2.0, (MinZ + MaxZ) / 2.0);
	for (size_t i = 0; i < Data->RawVertexCoordinatesDoublePrecision.size(); i++)
		Data->RawVertexCoordinatesDoublePrecision[i] -= ShiftToApply;

	LastAppliedShift = ShiftToApply;
}

void FEObjLoader::ProcessRawData(FERawOBJData* Data)
{
	if (bForcePositionNormalization)
	{
		if (bUseDoublePrecisionForReadingCoordinates)
		{
			NormalizeVertexPositionsDoublePrecision(Data);
		}
		else
		{
			NormalizeVertexPositions(Data);
		}
	}

	// Convert normalized vertex coordinates from double to float
	if (bUseDoublePrecisionForReadingCoordinates)
	{
		Data->RawVertexCoordinates.resize(Data->RawVertexCoordinatesDoublePrecision.size());
		for (size_t i = 0; i < Data->RawVertexCoordinatesDoublePrecision.size(); i++)
		{
			Data->RawVertexCoordinates[i] = glm::vec3(Data->RawVertexCoordinatesDoublePrecision[i]);
		}
	}

	if (bHaveTextureCoord && bHaveNormalCoord)
	{
		std::vector<std::pair<int, float>> DoubledVertexMaterialIndices;
		if (bDoubleVertexOnSeams)
		{
			std::vector<FEObjLoader::VertexThatNeedDoubling> VertexList;
			std::unordered_map<int, int> IndexesMap;

			for (size_t i = 0; i < Data->RawIndices.size(); i += 3)
			{
				IndexesMap[Data->RawIndices[i]] = static_cast<int>(i);
			}

			for (size_t i = 0; i < Data->RawIndices.size(); i += 3)
			{
				if (IndexesMap.find(Data->RawIndices[i]) != IndexesMap.end())
				{
					size_t j = IndexesMap.find(Data->RawIndices[i])->second;
					std::swap(i, j);

					const bool bTextureCoordRequiresSplit = Data->RawIndices[i + 1] != Data->RawIndices[j + 1];
					const bool bNormalRequiresSplit = Data->RawIndices[i + 2] != Data->RawIndices[j + 2];
					if (Data->RawIndices[i] == Data->RawIndices[j] && (bTextureCoordRequiresSplit || bNormalRequiresSplit))
					{
						// We do not need to add first appearance of vertex that we need to double.
						FEObjLoader::VertexThatNeedDoubling NewVertex = FEObjLoader::VertexThatNeedDoubling(static_cast<int>(j), Data->RawIndices[j], Data->RawIndices[j + 1], Data->RawIndices[j + 2]);
						if (std::find(VertexList.begin(), VertexList.end(), NewVertex) == VertexList.end())
						{
							VertexList.push_back(NewVertex);
						}
					}

					std::swap(i, j);
				}
			}

			for (auto& Vertex : VertexList)
			{
				if (Vertex.bWasDone) continue;

				Data->RawVertexCoordinates.push_back(Data->RawVertexCoordinates[Vertex.ActualIndex - 1]);

				int NewVertexIndex = static_cast<int>(Data->RawVertexCoordinates.size());
				Data->RawIndices[Vertex.IndexInArray] = NewVertexIndex;
				Vertex.bWasDone = true;

				// Preserve matIndex!
				for (size_t i = 0; i < Data->MaterialRecords.size(); i++)
				{
					if (Vertex.ActualIndex >= (static_cast<int>(Data->MaterialRecords[i].MinVertexIndex + 1)) && Vertex.ActualIndex <= (static_cast<int>(Data->MaterialRecords[i].MaxVertexIndex + 1)))
					{
						DoubledVertexMaterialIndices.push_back(std::make_pair(NewVertexIndex, static_cast<float>(i)));
					}
				}

				for (auto& VertexNext : VertexList)
				{
					if (VertexNext.bWasDone) continue;
					if (Vertex.IndexInArray == VertexNext.IndexInArray && (Vertex.TextureCoordinateIndex == VertexNext.TextureCoordinateIndex || Vertex.NormalIndex == VertexNext.NormalIndex))
					{
						Data->RawIndices[VertexNext.IndexInArray] = NewVertexIndex;
						VertexNext.bWasDone = true;
					}
				}
			}
		}

		if (bUseDoublePrecisionForReadingCoordinates)
			Data->DVerC.resize(Data->RawVertexCoordinatesDoublePrecision.size() * 3);
		Data->FVerC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FTexC.resize(Data->RawVertexCoordinates.size() * 2);
		Data->FNorC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FTanC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FInd.resize(0);
		Data->MaterialIDs.resize(Data->RawVertexCoordinates.size());

		for (size_t i = 0; i < Data->RawIndices.size(); i += 3)
		{
			// faces index in OBJ file begins from 1 not 0.
			int VIndex = Data->RawIndices[i] - 1;
			const int TIndex = Data->RawIndices[i + 1] - 1;
			const int NIndex = Data->RawIndices[i + 2] - 1;

			const int ShiftInVertexCoordinates = VIndex * 3;
			const int ShiftInTextureCoordinates = VIndex * 2;

			if (bUseDoublePrecisionForReadingCoordinates)
			{
				Data->DVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinatesDoublePrecision[VIndex][0];
				Data->DVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinatesDoublePrecision[VIndex][1];
				Data->DVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinatesDoublePrecision[VIndex][2];
			}

			Data->FVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinates[VIndex][0];
			Data->FVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinates[VIndex][1];
			Data->FVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinates[VIndex][2];

			// saving material ID in vertex attribute array
			for (size_t j = 0; j < Data->MaterialRecords.size(); j++)
			{
				if (VIndex >= static_cast<int>(Data->MaterialRecords[j].MinVertexIndex - 1) && VIndex <= static_cast<int>(Data->MaterialRecords[j].MaxVertexIndex - 1))
				{
					Data->MaterialIDs[VIndex] = static_cast<float>(j);
				}
			}

			Data->FTexC[ShiftInTextureCoordinates] = Data->RawTextureCoordinates[TIndex][0];
			Data->FTexC[ShiftInTextureCoordinates + 1] = 1 - Data->RawTextureCoordinates[TIndex][1];

			Data->FNorC[ShiftInVertexCoordinates] = Data->RawNormalCoordinates[NIndex][0];
			Data->FNorC[ShiftInVertexCoordinates + 1] = Data->RawNormalCoordinates[NIndex][1];
			Data->FNorC[ShiftInVertexCoordinates + 2] = Data->RawNormalCoordinates[NIndex][2];
	
			Data->FInd.push_back(VIndex);
		}

		if (bDoubleVertexOnSeams)
		{
			for (size_t j = 0; j < DoubledVertexMaterialIndices.size(); j++)
			{
				Data->MaterialIDs[DoubledVertexMaterialIndices[j].first - 1] = DoubledVertexMaterialIndices[j].second;
			}
		}

		CalculateTangents(Data);
	}
	else if (bHaveTextureCoord && !bHaveNormalCoord)
	{
		if (bUseDoublePrecisionForReadingCoordinates)
			Data->DVerC.resize(Data->RawVertexCoordinatesDoublePrecision.size() * 3);
		Data->FVerC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FTexC.resize(Data->RawVertexCoordinates.size() * 2);
		Data->FNorC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FTanC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FInd.resize(0);
		Data->MaterialIDs.resize(Data->RawVertexCoordinates.size());

		for (size_t i = 0; i < Data->RawIndices.size(); i+=2)
		{
			// faces index in OBJ file begins from 1 not 0.
			int VIndex = Data->RawIndices[i] - 1;
			int TIndex = Data->RawIndices[i + 1] - 1;

			const int ShiftInVertexCoordinates = VIndex * 3;
			const int ShiftInTextureCoordinates = VIndex * 2;

			if (bUseDoublePrecisionForReadingCoordinates)
			{
				Data->DVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinatesDoublePrecision[VIndex][0];
				Data->DVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinatesDoublePrecision[VIndex][1];
				Data->DVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinatesDoublePrecision[VIndex][2];
			}

			Data->FVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinates[VIndex][0];
			Data->FVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinates[VIndex][1];
			Data->FVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinates[VIndex][2];

			// Saving material ID in vertex attribute array.
			for (size_t i = 0; i < Data->MaterialRecords.size(); i++)
			{
				if (VIndex >= int(Data->MaterialRecords[i].MinVertexIndex - 1) && VIndex <= int(Data->MaterialRecords[i].MaxVertexIndex - 1))
				{
					Data->MaterialIDs[VIndex] = float(i);
				}
			}

			Data->FTexC[ShiftInTextureCoordinates] = Data->RawTextureCoordinates[TIndex][0];
			Data->FTexC[ShiftInTextureCoordinates + 1] = 1 - Data->RawTextureCoordinates[TIndex][1];

			Data->FInd.push_back(VIndex);
		}

		CalculateNormals(Data);
		CalculateTangents(Data);
	}
	else if (!bHaveTextureCoord && bHaveNormalCoord)
	{
		if (bUseDoublePrecisionForReadingCoordinates)
			Data->DVerC.resize(Data->RawVertexCoordinatesDoublePrecision.size() * 3);
		Data->FVerC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FTexC.resize(0);
		Data->FNorC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FTanC.resize(0);
		Data->FInd.resize(0);
		Data->MaterialIDs.resize(0);

		for (size_t i = 0; i < Data->RawIndices.size(); i += 2)
		{
			// Faces index in OBJ file begins from 1 not 0.
			int VIndex = Data->RawIndices[i] - 1;
			const int NIndex = Data->RawIndices[i + 1] - 1;

			const int ShiftInVertexCoordinates = VIndex * 3;

			if (bUseDoublePrecisionForReadingCoordinates)
			{
				Data->DVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinatesDoublePrecision[VIndex][0];
				Data->DVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinatesDoublePrecision[VIndex][1];
				Data->DVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinatesDoublePrecision[VIndex][2];
			}

			Data->FVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinates[VIndex][0];
			Data->FVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinates[VIndex][1];
			Data->FVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinates[VIndex][2];

			Data->FNorC[ShiftInVertexCoordinates] = Data->RawNormalCoordinates[NIndex][0];
			Data->FNorC[ShiftInVertexCoordinates + 1] = Data->RawNormalCoordinates[NIndex][1];
			Data->FNorC[ShiftInVertexCoordinates + 2] = Data->RawNormalCoordinates[NIndex][2];

			Data->FInd.push_back(VIndex);
		}
	}
	else
	{
		if (bUseDoublePrecisionForReadingCoordinates)
			Data->DVerC.resize(Data->RawVertexCoordinatesDoublePrecision.size() * 3);
		Data->FVerC.resize(Data->RawVertexCoordinates.size() * 3);
		Data->FTexC.resize(0);
		Data->FNorC.resize(0);
		Data->FTanC.resize(0);
		Data->FInd.resize(0);
		Data->MaterialIDs.resize(0);

		for (size_t i = 0; i < Data->RawIndices.size(); i++)
		{
			// Faces index in OBJ file begins from 1 not 0.
			int VIndex = Data->RawIndices[i] - 1;

			int ShiftInVertexCoordinates = VIndex * 3;

			if (bUseDoublePrecisionForReadingCoordinates)
			{
				Data->DVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinatesDoublePrecision[VIndex][0];
				Data->DVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinatesDoublePrecision[VIndex][1];
				Data->DVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinatesDoublePrecision[VIndex][2];
			}

			Data->FVerC[ShiftInVertexCoordinates] = Data->RawVertexCoordinates[VIndex][0];
			Data->FVerC[ShiftInVertexCoordinates + 1] = Data->RawVertexCoordinates[VIndex][1];
			Data->FVerC[ShiftInVertexCoordinates + 2] = Data->RawVertexCoordinates[VIndex][2];

			Data->FInd.push_back(VIndex);
		}

		Data->FNorC.resize(Data->RawVertexCoordinates.size() * 3);
		CalculateNormals(Data);
	}

	if (bHaveColors)
	{
		Data->FColorsC.resize(Data->RawVertexCoordinates.size() * 3);
		for (size_t i = 0; i < Data->RawIndices.size(); i++)
		{
			// Faces index in OBJ file begins from 1 not 0.
			int VIndex = Data->RawIndices[i] - 1;
			if (VIndex >= Data->RawVertexCoordinates.size())
				continue;
			const int ShiftInVertexCoordinates = VIndex * 3;

			Data->FColorsC[ShiftInVertexCoordinates] = Data->RawVertexColors[VIndex][0];
			Data->FColorsC[ShiftInVertexCoordinates + 1] = Data->RawVertexColors[VIndex][1];
			Data->FColorsC[ShiftInVertexCoordinates + 2] = Data->RawVertexColors[VIndex][2];
		}
	}
}

void FEObjLoader::ReadMaterialFile(const char* OriginalOBJFile)
{
	if (MaterialFileName.empty() || OriginalOBJFile == "")
		return;

	std::string MaterialFileFullPath = FILE_SYSTEM.GetDirectoryPath(OriginalOBJFile);
	MaterialFileFullPath += MaterialFileName;
	if (!FILE_SYSTEM.DoesFileExist(MaterialFileFullPath.c_str()))
	{
		LOG.Add(std::string("material file: ") + MaterialFileName + " was indicated in OBJ file but this file can't be located.", "FE_LOG_LOADING", FE_LOG_ERROR);
		return;
	}

	std::ifstream File;
	File.open(MaterialFileFullPath);

	if ((File.rdstate() & std::ifstream::failbit) != 0)
	{
		LOG.Add(std::string("can't load material file: ") + MaterialFileFullPath + " in function FEObjLoader::ReadMaterialFile.", "FE_LOG_LOADING", FE_LOG_ERROR);
		return;
	}

	std::stringstream FileData;
	FileData << File.rdbuf();
	File.close();

	std::string Line;
	while (std::getline(FileData, Line))
	{
		// read next line
		std::stringstream LineStream;
		LineStream << Line;

		ReadMaterialLine(LineStream);
	}
}

bool FEObjLoader::CheckCurrentMaterialObject()
{
	if (CurrentMaterialObject == nullptr)
	{
		LOG.Add("currentMaterialObject is nullptr in function FEObjLoader::CheckCurrentMaterialObject.", "FE_LOG_LOADING", FE_LOG_ERROR);
		return false;
	}

	if (CurrentMaterialObject->MaterialRecords.empty())
	{
		LOG.Add("MaterialRecords is empty in function FEObjLoader::CheckCurrentMaterialObject.", "FE_LOG_LOADING", FE_LOG_ERROR);
		return false;
	}

	return true;
}

void FEObjLoader::ReadMaterialLine(std::stringstream& LineStream)
{
	auto LookForFile = [&](std::string& FilePath) {
		if (CurrentMaterialObject->MaterialRecords[0].Name.find('/') != std::string::npos)
		{
			std::string Name = CurrentMaterialObject->MaterialRecords[0].Name;
			for (size_t i = Name.size() - 1; i > 0; i--)
			{
				if (Name[i] == '/')
				{
					Name.erase(Name.begin() + i, Name.end());
					break;
				}
			}

			const std::string NewPath = std::string(FILE_SYSTEM.GetDirectoryPath(CurrentFilePath.c_str())) + Name + "/" + FilePath;
			FilePath = NewPath;
		}
		else
		{
			const std::string NewPath = std::string(FILE_SYSTEM.GetDirectoryPath(CurrentFilePath.c_str())) + FilePath;
			FilePath = NewPath;
		}
	};

	std::string TemporaryString;
	std::string* StringEdited = nullptr;

	LineStream >> TemporaryString;
	// To lower case
	std::transform(TemporaryString.begin(), TemporaryString.end(), TemporaryString.begin(), [](const unsigned char C) { return std::tolower(C); });

	// if it is comment or object declaration or other not relevant info
	if (TemporaryString[0] == '#' || TemporaryString[0] == 'o')
	{
		// get to the next line
		return;
	}
	// if this line contains material declaration
	else if (TemporaryString.find("newmtl") != std::string::npos)
	{
		std::string MaterialName;
		LineStream >> MaterialName;

		for (size_t i = 0; i < LoadedObjects.size(); i++)
		{
			for (size_t j = 0; j < LoadedObjects[i]->MaterialRecords.size(); j++)
			{
				if (LoadedObjects[i]->MaterialRecords[j].Name == MaterialName)
				{
					CurrentMaterialObject = LoadedObjects[i];
					return;
				}
			}
		}
		
		LOG.Add(std::string("can't find material: ") + MaterialName + " from material file in function FEObjLoader::ReadMaterialLine.", "FE_LOG_LOADING", FE_LOG_ERROR);
	}
	// The diffuse texture map.
	else if (TemporaryString.find("map_kd") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].AlbedoMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
	// Specular color texture map
	else if (TemporaryString.find("map_ks") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].SpecularMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
	// Specular highlight component
	else if (TemporaryString.find("map_ns") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].SpecularHighlightMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
	// The alpha texture map
	else if (TemporaryString.find("map_d") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].AlphaMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
	// Some implementations use 'map_bump' instead of 'bump' below
	else if (TemporaryString.find("map_bump") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].NormalMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
	// Bump map (which by default uses luminance channel of the image)
	else if (TemporaryString.find("bump") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].NormalMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
	// Displacement map
	else if (TemporaryString.find("disp") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].DisplacementMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
	// Stencil decal texture (defaults to 'matte' channel of the image)
	else if (TemporaryString.find("decal") != std::string::npos)
	{
		if (!CheckCurrentMaterialObject())
			return;

		StringEdited = &CurrentMaterialObject->MaterialRecords[0].StencilDecalMapFile;
		std::getline(LineStream, *StringEdited);

		if ((*StringEdited)[0] == ' ')
			StringEdited->erase(StringEdited->begin());

		if (!FILE_SYSTEM.DoesFileExist(StringEdited->c_str()))
			LookForFile(*StringEdited);
	}
}

void FEObjLoader::ForceOneMesh(bool NewValue)
{
	bForceOneMesh = NewValue;
}

bool FEObjLoader::IsForcingOneMesh()
{
	return bForceOneMesh;
}

void FEObjLoader::ForcePositionNormalization(bool NewValue)
{
	bForcePositionNormalization = NewValue;
}

bool FEObjLoader::IsForcingPositionNormalization()
{
	return bForcePositionNormalization;
}

std::vector<FERawOBJData*>* FEObjLoader::GetLoadedObjects()
{
	return &LoadedObjects;
}

void FEObjLoader::UseDoublePrecisionForReadingCoordinates(bool NewValue)
{
	bUseDoublePrecisionForReadingCoordinates = NewValue;
}

bool FEObjLoader::IsUsingDoublePrecisionForReadingCoordinates()
{
	return bUseDoublePrecisionForReadingCoordinates;
}

void FEObjLoader::DoubleVertexOnSeams(bool NewValue)
{
	bDoubleVertexOnSeams = NewValue;
}

bool FEObjLoader::IsDoubleVertexOnSeams()
{
	return bDoubleVertexOnSeams;
}

bool FEObjLoader::SaveToOBJ(const char* FileName, FERawOBJData* Data)
{
	if (FileName == nullptr || Data == nullptr)
	{
		LOG.Add(std::string("Invalid parameters in function FEObjLoader::SaveToOBJ."), "FE_LOG_SAVING", FE_LOG_ERROR);
		return false;
	}

	std::ofstream File(FileName);
	if (!File.is_open())
	{
		LOG.Add(std::string("Failed to open file for writing in function FEObjLoader::SaveToOBJ: ") + FileName, "FE_LOG_SAVING", FE_LOG_ERROR);
		return false;
	}

	// Write header/comment
	File << "# OBJ file exported by FocalEngine\n";
	File << "# " << Data->RawVertexCoordinates.size() << " vertices\n";
	File << "# " << Data->RawTextureCoordinates.size() << " texture coordinates\n";
	File << "# " << Data->RawNormalCoordinates.size() << " normals\n";
	File << "# " << Data->RawIndices.size() / 3 << " faces\n\n";

	// Write material library reference if we have materials
	if (!Data->MaterialRecords.empty())
	{
		// Nothing to do here, we don't support writing MTL files
	}

	// Write vertices
	for (size_t i = 0; i < Data->RawVertexCoordinates.size(); i++)
	{
		File << "v " << Data->RawVertexCoordinates[i].x << " " 
			 << Data->RawVertexCoordinates[i].y << " " 
			 << Data->RawVertexCoordinates[i].z;

		// Add vertex colors if they exist
		if (bHaveColors && i < Data->RawVertexColors.size())
		{
			File << " " << Data->RawVertexColors[i].x << " "
				 << Data->RawVertexColors[i].y << " "
				 << Data->RawVertexColors[i].z;
		}

		File << "\n";
	}
	File << "\n";

	// Write texture coordinates
	if (bHaveTextureCoord)
	{
		for (size_t i = 0; i < Data->RawTextureCoordinates.size(); i++)
		{
			// OBJ format typically has Y flipped compared to OpenGL
			File << "vt " << Data->RawTextureCoordinates[i].x << " "
				 << (1.0f - Data->RawTextureCoordinates[i].y) << "\n";
		}
		File << "\n";
	}

	// Write normals
	if (bHaveNormalCoord)
	{
		for (size_t i = 0; i < Data->RawNormalCoordinates.size(); i++)
		{
			File << "vn " << Data->RawNormalCoordinates[i].x << " "
				 << Data->RawNormalCoordinates[i].y << " "
				 << Data->RawNormalCoordinates[i].z << "\n";
		}
		File << "\n";
	}

	size_t FaceCount = Data->RawIndices.size();
	for (size_t i = 0; i < FaceCount; i += 3)
	{
		// Write face indices
		// OBJ indices are 1-based, our internal indices are 0-based
		File << "f ";

		// Handle different formats based on what data we have
		if (bHaveTextureCoord && bHaveNormalCoord)
		{
			// Format: v/vt/vn
			for (size_t j = 0; j < 3; j++)
			{
				if (i + j < FaceCount)
				{
					int CurrentIndex = Data->RawIndices[i + j];
					int CurrentTextureIndex = Data->UVIndices[i + j];
					int CurrentNormalIndex = Data->NormalIndices[i + j];
					File << CurrentIndex << "/" << CurrentTextureIndex << "/" << CurrentNormalIndex << " ";
				}
			}
		}
		else if (bHaveTextureCoord && !bHaveNormalCoord)
		{
			// Format: v/vt
			for (size_t j = 0; j < 3; j++)
			{
				if (i + j < FaceCount)
				{
					int CurrentIndex = Data->RawIndices[i + j];
					int CurrentTextureIndex = Data->UVIndices[i + j];
					File << CurrentIndex << "/" << CurrentTextureIndex << " ";
				}
			}
		}
		else if (!bHaveTextureCoord && bHaveNormalCoord)
		{
			// Format: v//vn
			for (size_t j = 0; j < 3; j++)
			{
				if (i + j < FaceCount)
				{
					int CurrentIndex = Data->RawIndices[i + j];
					int CurrentNormalIndex = Data->NormalIndices[i + j];
					File << CurrentIndex << "//" << CurrentNormalIndex << " ";
				}
			}
		}
		else
		{
			// Format: v
			for (size_t j = 0; j < 3; j++)
			{
				if (i + j < FaceCount)
				{
					File << (Data->RawIndices[i + j]) << " ";
				}
			}
		}

		File << "\n";
	}

	File.close();
	LOG.Add(std::string("Successfully saved OBJ file: ") + FileName, "FE_LOG_SAVING", FE_LOG_INFO);
	return true;
}

glm::dvec3 FEObjLoader::GetLastAppliedShift() const
{
	return LastAppliedShift;
}