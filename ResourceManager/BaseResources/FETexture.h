#pragma once

#include "../Core/FEObject.h"

namespace FocalEngine
{
	enum class FE_TEXTURE_TYPE
	{
		FE_TEXTURE_NONE = 0,
		FE_TEXTURE_1D = 1,
		FE_TEXTURE_2D = 2,
		FE_TEXTURE_3D = 3,
		FE_TEXTURE_CUBE = 4
	};

	enum class FE_TEXTURE_MINMAG_FILTER_TYPE
	{
		NEAREST = 0,
		LINEAR = 1
	};

	enum class FE_TEXTURE_MIPMAP_FILTER_TYPE
	{
		NEAREST = 1,
		LINEAR = 2
	};

	enum class FE_TEXTURE_WRAP_TYPE
	{
		REPEAT = 0,
		MIRRORED_REPEAT = 1,
		CLAMP_TO_EDGE = 2,
		CLAMP_TO_BORDER = 3
	};

	class FEResourceManager;
	class FERenderer;
	class FEPostProcess;
	class FEFramebuffer;

	class FETexture : public FEObject
	{
		friend FEResourceManager;
		friend FERenderer;
		friend FEPostProcess;
		friend FEFramebuffer;
	public:
		static std::string TextureInternalFormatToString(GLint InternalFormat);

		FETexture(std::string Name, FE_TEXTURE_TYPE TextureType = FE_TEXTURE_TYPE::FE_TEXTURE_2D);
		FETexture(int Width, int Height, std::string Name, FE_TEXTURE_TYPE TextureType = FE_TEXTURE_TYPE::FE_TEXTURE_2D);
		FETexture(GLint InternalFormat, GLenum Format, int Width, int Height, std::string Name, FE_TEXTURE_TYPE TextureType = FE_TEXTURE_TYPE::FE_TEXTURE_2D);
		~FETexture();

		FE_TEXTURE_TYPE GetType() const;
		GLuint GetTextureID();
		FE_TEXTURE_MINMAG_FILTER_TYPE GetFilterType() const;
		void SetFilterType(FE_TEXTURE_MINMAG_FILTER_TYPE NewFilter);

		bool IsMipmappingEnabled() const;
		void SetMipmappingEnabled(bool Enabled);
		FE_TEXTURE_MIPMAP_FILTER_TYPE GetMipmapFilterType() const;
		void SetMipmapFilterType(FE_TEXTURE_MIPMAP_FILTER_TYPE NewFilter);

		FE_TEXTURE_WRAP_TYPE GetUWrapType() const;
		void SetUWrapType(FE_TEXTURE_WRAP_TYPE NewWrap);

		FE_TEXTURE_WRAP_TYPE GetVWrapType() const;
		void SetVWrapType(FE_TEXTURE_WRAP_TYPE NewWrap);

		FE_TEXTURE_WRAP_TYPE GetWWrapType() const;
		void SetWWrapType(FE_TEXTURE_WRAP_TYPE NewWrap);

		std::string GetFileName();

		virtual void Bind(const unsigned int TextureUnit = 0);
		virtual void UnBind();

		GLint GetInternalFormat();
		int GetWidth();
		int GetHeight();
		int GetDepth();
		size_t GetMemorySize() const;

		glm::vec4 GetMinValue();
		glm::vec4 GetNormalizedMinValue();
		glm::vec4 GetMaxValue();
		glm::vec4 GetNormalizedMaxValue();

		// Sides of a cube texture follow one after another: +X, -X, +Y, -Y, +Z, -Z.
		unsigned char* GetRawData(size_t* RawDataSize = nullptr);
		void UpdateRawData(unsigned char* NewRawData, size_t MipmapCount = 1);

		void ForceUpdateMinMaxValues();
	private:
		GLuint TextureID = -1;
		void GetNewGlTextureID();

		FE_TEXTURE_TYPE Type = FE_TEXTURE_TYPE::FE_TEXTURE_NONE;
		GLenum GetGLTarget() const;

		std::string FileName;
		bool bHDR = false;

		int Width = 0;
		int Height = 0;
		int Depth = 1;
		GLint InternalFormat;
		GLenum Format;
		GLuint DefaultTextureUnit = -1;

		glm::vec4 MinValue = glm::vec4(std::numeric_limits<float>::max());
		glm::vec4 MaxValue = glm::vec4(-std::numeric_limits<float>::max());
		void UpdateMinMaxValues(const unsigned char* RawData);

		FE_TEXTURE_MINMAG_FILTER_TYPE Filter = FE_TEXTURE_MINMAG_FILTER_TYPE::LINEAR;
		bool bMipmappingEnabled = true;
		FE_TEXTURE_MIPMAP_FILTER_TYPE MipmapFilter = FE_TEXTURE_MIPMAP_FILTER_TYPE::LINEAR;
		FE_TEXTURE_WRAP_TYPE WrapU = FE_TEXTURE_WRAP_TYPE::REPEAT;
		FE_TEXTURE_WRAP_TYPE WrapV = FE_TEXTURE_WRAP_TYPE::REPEAT;
		FE_TEXTURE_WRAP_TYPE WrapW = FE_TEXTURE_WRAP_TYPE::REPEAT;
		void ApplyWrapType(GLenum CoordinateAxis, FE_TEXTURE_WRAP_TYPE Wrap);
		void AddToOnDeleteCallBackList(const FEUUID& ObjectID);
		void EraseFromOnDeleteCallBackList(const FEUUID& ObjectID);

		static std::vector<GLuint> PreventAutoDeletionList;
		static void MarkAsPersistent(GLuint TextureID);
	};
}