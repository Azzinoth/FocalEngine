#include "FETexture.h"
#include "../ResourceManager/FEResourceManager.h"
#include "glm/gtc/packing.hpp"
using namespace FocalEngine;

FETexture::FETexture(const std::string Name, FE_TEXTURE_TYPE TextureType) : FEObject(FE_TEXTURE, Name)
{
	this->Type = TextureType;
	this->Name = Name;

	GetNewGlTextureID();
}

FETexture::FETexture(const int Width, const int Height, const std::string Name, FE_TEXTURE_TYPE TextureType) : FEObject(FE_TEXTURE, Name)
{
	this->Type = TextureType;
	this->Name = Name;
	this->Width = Width;
	this->Height = Height;

	GetNewGlTextureID();
	Bind(0);
	RESOURCE_MANAGER.Upload2DTextureDataToGPU(this, 0, GL_RGB, Width, Height, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
	SetFilterType(FE_TEXTURE_MINMAG_FILTER_TYPE::LINEAR);
	UnBind();
}

FETexture::FETexture(const GLint InternalFormat, const GLenum Format, const int Width, const int Height, const std::string Name, FE_TEXTURE_TYPE TextureType) : FEObject(FE_TEXTURE, Name)
{
	this->Type = TextureType;
	this->Width = Width;
	this->Height = Height;
	this->InternalFormat = InternalFormat;
	this->Format = Format;

	GetNewGlTextureID();
	Bind(0);
	RESOURCE_MANAGER.Upload2DTextureDataToGPU(this, 0, InternalFormat, Width, Height, Format, GL_UNSIGNED_BYTE, nullptr);
	SetFilterType(FE_TEXTURE_MINMAG_FILTER_TYPE::LINEAR);
	// to-do: it is needed for screen space effects but could interfere with other purposes
	SetUWrapType(FE_TEXTURE_WRAP_TYPE::CLAMP_TO_EDGE);
	SetVWrapType(FE_TEXTURE_WRAP_TYPE::CLAMP_TO_EDGE);

	if (InternalFormat == GL_RGBA16F || InternalFormat == GL_RGB16F || InternalFormat == GL_RGB32F || InternalFormat == GL_RGBA32F)
		bHDR = true;
}

FE_TEXTURE_TYPE FETexture::GetType() const
{
	return Type;
}

GLenum FETexture::GetGLTarget() const
{
	switch (Type)
	{
		case FE_TEXTURE_TYPE::FE_TEXTURE_3D:
			return GL_TEXTURE_3D;
		case FE_TEXTURE_TYPE::FE_TEXTURE_CUBE:
			return GL_TEXTURE_CUBE_MAP;
		default:
			return GL_TEXTURE_2D;
	}
}

void FETexture::GetNewGlTextureID()
{
	FE_GL_ERROR(glGenTextures(1, &TextureID));
}

FETexture::~FETexture()
{
	for (size_t i = 0; i < PreventAutoDeletionList.size(); i++)
	{
		if (PreventAutoDeletionList[i] == TextureID)
			return;
	}
#ifdef FE_GPUMEM_ALLOCATION_LOGGING
	LOG.Add("Texture deleted with width: " + std::to_string(Width) + " height: " + std::to_string(Height), "FE_GPU_ALLOCATIONS");
#endif
	FE_GL_ERROR(glDeleteTextures(1, &TextureID));
}

GLuint FETexture::GetTextureID()
{
	return TextureID;
}

void FETexture::Bind(const unsigned int TextureUnit)
{
	DefaultTextureUnit = TextureUnit;
	FE_GL_ERROR(glActiveTexture(GL_TEXTURE0 + TextureUnit));

	FE_GL_ERROR(glBindTexture(GetGLTarget(), TextureID));
}

void FETexture::UnBind()
{
	if (DefaultTextureUnit != -1)
	{
		FE_GL_ERROR(glActiveTexture(GL_TEXTURE0 + DefaultTextureUnit));
		FE_GL_ERROR(glBindTexture(GetGLTarget(), 0));
	}
}

std::string FETexture::GetFileName()
{
	return FileName;
}

GLint FETexture::GetInternalFormat()
{
	return InternalFormat;
}

int FETexture::GetWidth()
{
	return Width;
}

int FETexture::GetHeight()
{
	return Height;
}

int FETexture::GetDepth()
{
	return Depth;
}

static size_t EstimateBytesPerPixel(const GLint InternalFormat)
{
	switch (InternalFormat)
	{
		case GL_RED: return 1;
		case GL_R16: return 2;
		case GL_RG16F: return 4;
		case GL_RGB: return 3;
		case GL_RGBA: return 4;
		case GL_RGBA16F: return 8;
		case GL_DEPTH_COMPONENT32: return 4;
		case GL_DEPTH24_STENCIL8: return 4;
		default: return 4;
	}
}

size_t FETexture::GetMemorySize() const
{
	const bool bCompressed = InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT || InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
	const int MaxDimension = std::max({ Width, Height, Depth });
	size_t SideMemorySize = 0;
	for (int Level = 0; (MaxDimension >> Level) > 0; Level++)
	{
		// OpenGL gives 0 for a mipmap that the texture does not have.
		GLint LevelWidth = 0;
		GLint LevelHeight = 0;
		GLint LevelDepth = 0;
		FE_GL_ERROR(glGetTextureLevelParameteriv(TextureID, Level, GL_TEXTURE_WIDTH, &LevelWidth));
		FE_GL_ERROR(glGetTextureLevelParameteriv(TextureID, Level, GL_TEXTURE_HEIGHT, &LevelHeight));
		FE_GL_ERROR(glGetTextureLevelParameteriv(TextureID, Level, GL_TEXTURE_DEPTH, &LevelDepth));

		if (bCompressed)
		{
			// Compressed formats store blocks of 4 x 4 pixels.
			const size_t BlockCount = static_cast<size_t>((LevelWidth + 3) / 4) * ((LevelHeight + 3) / 4) * LevelDepth;
			SideMemorySize += BlockCount * (InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT ? 8 : 16);
		}
		else
		{
			SideMemorySize += static_cast<size_t>(LevelWidth) * LevelHeight * LevelDepth * EstimateBytesPerPixel(InternalFormat);
		}
	}

	return Type == FE_TEXTURE_TYPE::FE_TEXTURE_CUBE ? SideMemorySize * 6 : SideMemorySize;
}

FE_TEXTURE_MINMAG_FILTER_TYPE FETexture::GetFilterType() const
{
	return Filter;
}

void FETexture::SetFilterType(FE_TEXTURE_MINMAG_FILTER_TYPE NewFilter)
{
	Filter = NewFilter;

	const GLenum TextureType = GetGLTarget();
	switch (Filter)
	{
		case FocalEngine::FE_TEXTURE_MINMAG_FILTER_TYPE::NEAREST:
		{
			FE_GL_ERROR(glBindTexture(TextureType, TextureID));
			FE_GL_ERROR(glTexParameteri(TextureType, GL_TEXTURE_MIN_FILTER, GL_NEAREST));
			FE_GL_ERROR(glTexParameteri(TextureType, GL_TEXTURE_MAG_FILTER, GL_NEAREST));
			break;
		}
		case FocalEngine::FE_TEXTURE_MINMAG_FILTER_TYPE::LINEAR:
		{
			FE_GL_ERROR(glBindTexture(TextureType, TextureID));
			FE_GL_ERROR(glTexParameteri(TextureType, GL_TEXTURE_MIN_FILTER, GL_LINEAR));
			FE_GL_ERROR(glTexParameteri(TextureType, GL_TEXTURE_MAG_FILTER, GL_LINEAR));
			break;
		}
		default:
			break;
	}
}

bool FETexture::IsMipmappingEnabled() const
{
	return bMipmappingEnabled;
}

void FETexture::SetMipmappingEnabled(bool Enabled)
{
	bMipmappingEnabled = Enabled;

	const GLenum TextureType = GetGLTarget();
	FE_GL_ERROR(glBindTexture(TextureType, TextureID));

	if (Enabled)
	{
		FE_GL_ERROR(glGenerateMipmap(TextureType));
		// FE_TO_DO: Make it configurable.
		FE_GL_ERROR(glTexParameterf(TextureType, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16.0f));
		FE_GL_ERROR(glTexParameterf(TextureType, GL_TEXTURE_LOD_BIAS, 0.0f));
	}
	else
	{
		FE_GL_ERROR(glTexParameterf(TextureType, GL_TEXTURE_MAX_ANISOTROPY_EXT, 1.0f));
		FE_GL_ERROR(glTexParameterf(TextureType, GL_TEXTURE_LOD_BIAS, 0.0f));
	}
}

FE_TEXTURE_MIPMAP_FILTER_TYPE FETexture::GetMipmapFilterType() const
{
	return MipmapFilter;
}

void FETexture::SetMipmapFilterType(FE_TEXTURE_MIPMAP_FILTER_TYPE NewFilter)
{
	MipmapFilter = NewFilter;

	const GLenum TextureType = GetGLTarget();
	switch (Filter)
	{
		case FocalEngine::FE_TEXTURE_MINMAG_FILTER_TYPE::NEAREST:
		{
			FE_GL_ERROR(glBindTexture(TextureType, TextureID));
			FE_GL_ERROR(glTexParameteri(TextureType, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST));
			break;
		}
		case FocalEngine::FE_TEXTURE_MINMAG_FILTER_TYPE::LINEAR:
		{
			FE_GL_ERROR(glBindTexture(TextureType, TextureID));
			FE_GL_ERROR(glTexParameteri(TextureType, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR));
			break;
		}
		default:
			break;
	}
}

void FETexture::ApplyWrapType(GLenum CoordinateAxis, FE_TEXTURE_WRAP_TYPE Wrap)
{
	GLint GLWrap = GL_REPEAT;
	switch (Wrap)
	{
		case FE_TEXTURE_WRAP_TYPE::REPEAT:
			GLWrap = GL_REPEAT;
			break;
		case FE_TEXTURE_WRAP_TYPE::MIRRORED_REPEAT:
			GLWrap = GL_MIRRORED_REPEAT;
			break;
		case FE_TEXTURE_WRAP_TYPE::CLAMP_TO_EDGE:
			GLWrap = GL_CLAMP_TO_EDGE;
			break;
		case FE_TEXTURE_WRAP_TYPE::CLAMP_TO_BORDER:
			GLWrap = GL_CLAMP_TO_BORDER;
			break;
		default:
			break;
	}

	const GLenum TextureType = GetGLTarget();
	FE_GL_ERROR(glBindTexture(TextureType, TextureID));
	FE_GL_ERROR(glTexParameteri(TextureType, CoordinateAxis, GLWrap));
}

FE_TEXTURE_WRAP_TYPE FETexture::GetUWrapType() const
{
	return WrapU;
}

void FETexture::SetUWrapType(FE_TEXTURE_WRAP_TYPE NewWrap)
{
	WrapU = NewWrap;
	ApplyWrapType(GL_TEXTURE_WRAP_S, NewWrap);
}

FE_TEXTURE_WRAP_TYPE FETexture::GetVWrapType() const
{
	return WrapV;
}

void FETexture::SetVWrapType(FE_TEXTURE_WRAP_TYPE NewWrap)
{
	WrapV = NewWrap;
	ApplyWrapType(GL_TEXTURE_WRAP_T, NewWrap);
}

FE_TEXTURE_WRAP_TYPE FETexture::GetWWrapType() const
{
	return WrapW;
}

void FETexture::SetWWrapType(FE_TEXTURE_WRAP_TYPE NewWrap)
{
	WrapW = NewWrap;
	ApplyWrapType(GL_TEXTURE_WRAP_R, NewWrap);
}

glm::vec4 FETexture::GetMinValue()
{
	// FE_TO_DO: Implement better staleness check.
	if (MinValue == glm::vec4(std::numeric_limits<float>::max()))
		ForceUpdateMinMaxValues();

	return MinValue;
}

glm::vec4 FETexture::GetNormalizedMinValue()
{
	// FE_TO_DO: Implement better staleness check.
	if (MinValue == glm::vec4(std::numeric_limits<float>::max()))
		ForceUpdateMinMaxValues();

	glm::vec4 RawValue = MinValue;
	float Scale = 1.0f;
	if (GetInternalFormat() == GL_R16)
	{
		Scale = 65535.0f;
	}
	else if (GetInternalFormat() == GL_RED)
	{
		Scale = 255.0f;
	}

	return RawValue / Scale;
}

glm::vec4 FETexture::GetMaxValue()
{
	// FE_TO_DO: Implement better staleness check.
	if (MaxValue == glm::vec4(-std::numeric_limits<float>::max()))
		ForceUpdateMinMaxValues();

	return MaxValue;
}

glm::vec4 FETexture::GetNormalizedMaxValue()
{
	// FE_TO_DO: Implement better staleness check.
	if (MaxValue == glm::vec4(-std::numeric_limits<float>::max()))
		ForceUpdateMinMaxValues();

	glm::vec4 RawValue = MaxValue;
	float Scale = 1.0f;
	if (GetInternalFormat() == GL_R16)
	{
		Scale = 65535.0f;
	}
	else if (GetInternalFormat() == GL_RED)
	{
		Scale = 255.0f;
	}

	return RawValue / Scale;
}

void FETexture::AddToOnDeleteCallBackList(const FEUUID& ObjectID)
{
	CallListOnDeleteFEObject.push_back(ObjectID);
}

void FETexture::EraseFromOnDeleteCallBackList(const FEUUID& ObjectID)
{
	for (size_t i = 0; i < CallListOnDeleteFEObject.size(); i++)
	{
		if (CallListOnDeleteFEObject[i] == ObjectID)
		{
			CallListOnDeleteFEObject.erase(CallListOnDeleteFEObject.begin() + i, CallListOnDeleteFEObject.begin() + i + 1);
			break;
		}
	}
}

std::string FETexture::TextureInternalFormatToString(const GLint InternalFormat)
{
	std::string Result;

	if (InternalFormat == GL_RGBA)
	{
		Result += "GL_RGBA";
	}
	else if (InternalFormat == GL_RED)
	{
		Result += "GL_RED";
	}
	else if (InternalFormat == GL_R16)
	{
		Result += "GL_R16";
	}
	else if (InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT)
	{
		Result += "GL_COMPRESSED_RGBA_S3TC_DXT5_EXT";
	}
	else if (InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT)
	{
		Result += "GL_COMPRESSED_RGBA_S3TC_DXT1_EXT";
	}
	
	return Result;
}

std::vector<GLuint> FETexture::PreventAutoDeletionList = std::vector<GLuint>();
void FETexture::MarkAsPersistent(const GLuint TextureID)
{
	PreventAutoDeletionList.push_back(TextureID);
}

unsigned char* FETexture::GetRawData(size_t* RawDataSize)
{
	unsigned char* Result = nullptr;
	if (RawDataSize != nullptr)
		*RawDataSize = 0;

	if (InternalFormat != GL_RGBA &&
		InternalFormat != GL_RGB &&
		InternalFormat != GL_RED &&
		InternalFormat != GL_R16 &&
		InternalFormat != GL_RG16F &&
		InternalFormat != GL_COMPRESSED_RGBA_S3TC_DXT5_EXT &&
		InternalFormat != GL_COMPRESSED_RGBA_S3TC_DXT1_EXT &&
		InternalFormat != GL_RGBA16F &&
		InternalFormat != GL_DEPTH24_STENCIL8 &&
		InternalFormat != GL_DEPTH_COMPONENT32 &&
		InternalFormat != GL_R32F)
	{
		LOG.Add("FETexture::GetRawData InternalFormat is not supported", "FE_LOG_SAVING", FE_LOG_ERROR);
		return Result;
	}

	Bind();

	const size_t SidePixelsCount = Width * Height * (Type == FE_TEXTURE_TYPE::FE_TEXTURE_3D ? Depth : 1);
	const size_t PixelsCount = Type == FE_TEXTURE_TYPE::FE_TEXTURE_CUBE ? SidePixelsCount * 6 : SidePixelsCount;
	auto ReadPixels = [&](const GLenum PixelFormat, const GLenum PixelDataType, const size_t PixelSize) {
		if (Type == FE_TEXTURE_TYPE::FE_TEXTURE_CUBE)
		{
			for (int Side = 0; Side < 6; Side++)
				FE_GL_ERROR(glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X + Side, 0, PixelFormat, PixelDataType, Result + SidePixelsCount * Side * PixelSize));
		}
		else
		{
			FE_GL_ERROR(glGetTexImage(GetGLTarget(), 0, PixelFormat, PixelDataType, Result));
		}
	};

	if (InternalFormat == GL_R32F)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * sizeof(float);
		Result = new unsigned char[PixelsCount * sizeof(float)];
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
		ReadPixels(GL_RED, GL_FLOAT, sizeof(float));
	}
	else if (InternalFormat == GL_RG16F)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * 2 * sizeof(unsigned short);
		Result = new unsigned char[PixelsCount * 2 * sizeof(unsigned short)];
		glPixelStorei(GL_PACK_ALIGNMENT, 2);
		ReadPixels(GL_RG, GL_HALF_FLOAT, 2 * sizeof(unsigned short));
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
	}
	else if (InternalFormat == GL_DEPTH_COMPONENT32)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * sizeof(float);
		Result = new unsigned char[PixelsCount * sizeof(float)];
		ReadPixels(GL_DEPTH_COMPONENT, GL_FLOAT, sizeof(float));
	}
	else if (InternalFormat == GL_DEPTH24_STENCIL8)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * 4;
		Result = new unsigned char[PixelsCount * 4];
		ReadPixels(GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, 4);
	}
	else if (InternalFormat == GL_RGBA16F)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * 4 * sizeof(unsigned short);

		Result = new unsigned char[PixelsCount * 4 * sizeof(unsigned short)];
		glPixelStorei(GL_PACK_ALIGNMENT, 2);
		ReadPixels(GL_RGBA, GL_HALF_FLOAT, 4 * sizeof(unsigned short));
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
	}
	else if (InternalFormat == GL_R16)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * 2;
		Result = new unsigned char[PixelsCount * 2];
		glPixelStorei(GL_PACK_ALIGNMENT, 2);
		ReadPixels(GL_RED, GL_UNSIGNED_SHORT, 2);
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
	}
	else if (InternalFormat == GL_RED)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount;
		Result = new unsigned char[PixelsCount];
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		ReadPixels(GL_RED, GL_UNSIGNED_BYTE, 1);
		glPixelStorei(GL_PACK_ALIGNMENT, 4);
	}
	// Check GL_COMPRESSED_RGBA_S3TC_DXT5_EXT and GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
	else if (InternalFormat == GL_RGBA || InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT || InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * 4;
		Result = new unsigned char[PixelsCount * 4];
		ReadPixels(GL_RGBA, GL_UNSIGNED_BYTE, 4);
	}
	else if (InternalFormat == GL_RGB)
	{
		if (RawDataSize != nullptr)
			*RawDataSize = PixelsCount * 3;
		Result = new unsigned char[PixelsCount * 3];
		ReadPixels(GL_RGB, GL_UNSIGNED_BYTE, 3);
	}

	return Result;
}

void FETexture::UpdateRawData(unsigned char* NewRawData, const size_t MipmapCount)
{
	if (Type == FE_TEXTURE_TYPE::FE_TEXTURE_CUBE)
	{
		LOG.Add("FETexture::UpdateRawData cube textures are not supported", "FE_LOG_SAVING", FE_LOG_ERROR);
		return;
	}

	if (InternalFormat != GL_RGBA &&
		InternalFormat != GL_RED &&
		InternalFormat != GL_R16 &&
		InternalFormat != GL_R32F &&
		InternalFormat != GL_RGBA16F &&
		InternalFormat != GL_COMPRESSED_RGBA_S3TC_DXT5_EXT &&
		InternalFormat != GL_COMPRESSED_RGBA_S3TC_DXT1_EXT)
	{
		LOG.Add("FETexture::UpdateRawData internalFormat of texture is not supported", "FE_LOG_SAVING", FE_LOG_ERROR);
		return;
	}

	if (InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT || InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT)
	{
		InternalFormat = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
		for (size_t i = 3; i < static_cast<size_t>(GetWidth() * GetHeight() * 4); i += 4)
		{
			if (NewRawData[i] != 255)
			{
				InternalFormat = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
				break;
			}
		}
	}

	FE_GL_ERROR(glDeleteTextures(1, &TextureID));
	FE_GL_ERROR(glGenTextures(1, &TextureID));
	FE_GL_ERROR(glBindTexture(GL_TEXTURE_2D, TextureID));

	if (InternalFormat == GL_RGBA16F)
	{
		glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
		FE_GL_ERROR(glTexStorage2D(GL_TEXTURE_2D, static_cast<int>(MipmapCount), GL_RGBA16F, GetWidth(), GetHeight()));
		FE_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GetWidth(), GetHeight(), GL_RGBA, GL_HALF_FLOAT, (void*)(NewRawData)));
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}
	else if (InternalFormat == GL_RGBA)
	{
		FE_GL_ERROR(glTexStorage2D(GL_TEXTURE_2D, static_cast<int>(MipmapCount), GL_RGBA8, GetWidth(), GetHeight()));
		FE_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GetWidth(), GetHeight(), GL_RGBA, GL_UNSIGNED_BYTE, (void*)(NewRawData)));
	}
	else if (InternalFormat == GL_RED)
	{
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		FE_GL_ERROR(glTexStorage2D(GL_TEXTURE_2D, static_cast<int>(MipmapCount), GL_R8, GetWidth(), GetHeight()));
		FE_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GetWidth(), GetHeight(), GL_RED, GL_UNSIGNED_BYTE, (void*)(NewRawData)));
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}
	else if (InternalFormat == GL_R16)
	{
		glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
		FE_GL_ERROR(glTexStorage2D(GL_TEXTURE_2D, static_cast<int>(MipmapCount), GL_R16, GetWidth(), GetHeight()));
		FE_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GetWidth(), GetHeight(), GL_RED, GL_UNSIGNED_SHORT, (void*)(NewRawData)));
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}
	else if (InternalFormat == GL_R32F)
	{
		FE_GL_ERROR(glTexStorage2D(GL_TEXTURE_2D, static_cast<int>(MipmapCount), GL_R32F, GetWidth(), GetHeight()));
		FE_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GetWidth(), GetHeight(), GL_RED, GL_FLOAT, (void*)(NewRawData)));
	}
	else
	{
		FE_GL_ERROR(glTexStorage2D(GL_TEXTURE_2D, static_cast<int>(MipmapCount), InternalFormat, GetWidth(), GetHeight()));
		FE_GL_ERROR(glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GetWidth(), GetHeight(), GL_RGBA, GL_UNSIGNED_BYTE, (void*)(NewRawData)));
	}

	UpdateMinMaxValues(NewRawData);
}

template <typename ComponentType>
static void AccumulateMinMax(const ComponentType* Data, const size_t PixelCount, const int ChannelCount, glm::vec4& OutMin, glm::vec4& OutMax)
{
	for (size_t Pixel = 0; Pixel < PixelCount; Pixel++)
	{
		for (int Channel = 0; Channel < ChannelCount; Channel++)
		{
			const float Value = static_cast<float>(Data[Pixel * ChannelCount + Channel]);
			if (Value < OutMin[Channel])
				OutMin[Channel] = Value;
			if (Value > OutMax[Channel])
				OutMax[Channel] = Value;
		}
	}
}

static void AccumulateMinMaxHalf(const unsigned short* Data, const size_t PixelCount, const int ChannelCount, glm::vec4& OutMin, glm::vec4& OutMax)
{
	for (size_t Pixel = 0; Pixel < PixelCount; Pixel++)
	{
		for (int Channel = 0; Channel < ChannelCount; Channel++)
		{
			const float Value = glm::unpackHalf1x16(Data[Pixel * ChannelCount + Channel]);
			if (Value < OutMin[Channel])
				OutMin[Channel] = Value;
			if (Value > OutMax[Channel])
				OutMax[Channel] = Value;
		}
	}
}

void FETexture::UpdateMinMaxValues(const unsigned char* RawData)
{
	// Re-seed the empty interval on every call so re-computation stays correct.
	MinValue = glm::vec4(std::numeric_limits<float>::max());
	MaxValue = glm::vec4(-std::numeric_limits<float>::max());

	if (RawData == nullptr)
		return;

	size_t PixelCount = static_cast<size_t>(Width) * static_cast<size_t>(Height) * (Type == FE_TEXTURE_TYPE::FE_TEXTURE_3D ? static_cast<size_t>(Depth) : 1);
	if (Type == FE_TEXTURE_TYPE::FE_TEXTURE_CUBE)
		PixelCount *= 6;

	if (PixelCount == 0)
		return;

	// Interpret RawData with the same channel count and component type that UpdateRawData uploads it with.
	if (InternalFormat == GL_RED)
	{
		AccumulateMinMax(RawData, PixelCount, 1, MinValue, MaxValue);
	}
	else if (InternalFormat == GL_RGBA ||
			 InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT ||
			 InternalFormat == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT)
	{
		AccumulateMinMax(RawData, PixelCount, 4, MinValue, MaxValue);
	}
	else if (InternalFormat == GL_R16)
	{
		AccumulateMinMax(reinterpret_cast<const unsigned short*>(RawData), PixelCount, 1, MinValue, MaxValue);
	}
	else if (InternalFormat == GL_RGBA16)
	{
		AccumulateMinMax(reinterpret_cast<const unsigned short*>(RawData), PixelCount, 4, MinValue, MaxValue);
	}
	else if (InternalFormat == GL_R32F)
	{
		AccumulateMinMax(reinterpret_cast<const float*>(RawData), PixelCount, 1, MinValue, MaxValue);
	}
	else if (InternalFormat == GL_RGBA32F)
	{
		AccumulateMinMax(reinterpret_cast<const float*>(RawData), PixelCount, 4, MinValue, MaxValue);
	}
	else if (InternalFormat == GL_R16F)
	{
		AccumulateMinMaxHalf(reinterpret_cast<const unsigned short*>(RawData), PixelCount, 1, MinValue, MaxValue);
	}
	else if (InternalFormat == GL_RGBA16F)
	{
		AccumulateMinMaxHalf(reinterpret_cast<const unsigned short*>(RawData), PixelCount, 4, MinValue, MaxValue);
	}
}

void FETexture::ForceUpdateMinMaxValues()
{
	UpdateMinMaxValues(GetRawData());
}