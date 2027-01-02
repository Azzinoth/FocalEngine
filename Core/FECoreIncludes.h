#pragma once
#pragma warning (disable: 4752)     // found Intel(R) Advanced Vector Extensions; consider using / arch:AVX	FocalEnginePrivate
#pragma warning (disable: 4334)     // '<<': result of 32-bit shift implicitly converted to 64 bits (was 64-bit shift intended?) in lodepng.cpp

#include "FEBasicApplication.h"
#include "FocalEngineAPI.h"
#include <iostream>
#include <fstream>
#include <sstream>

// run time checking(/RTC) makes the Microsoft implementation of std containers 
// *very* slow in debug builds !
// So in visual studio go to Project -> Properties -> C/C++ -> Code Generation -> Basic Runtime Checks and set to "Default"
#include <map>
#define GLM_FORCE_XYZW_ONLY
#include "glm/vec3.hpp"
#include "glm/vec4.hpp"
#include "glm/mat4x4.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.inl"
#include "glm/gtx/quaternion.hpp"
#include "glm/gtx/matrix_decompose.hpp"

#include "jsoncpp/json/json.h"

#include <xmmintrin.h>
#include <stdlib.h>
#include <random>

#define ANGLE_TORADIANS_COF glm::pi<float>() / 180.0f
#define RADIANS_TOANGLE_COF 180.0f / glm::pi<float>()

#ifdef FE_DEBUG_ENABLED
	#define FE_GL_ERROR(GLCall)																										  \
	{																																  \
		GLCall;																														  \
		GLenum Error = glGetError();																								  \
        if (Error != GL_NO_ERROR)																									  \
        {																															  \
			std::string ErrorMessage = "OpenGL Error: " + std::to_string(Error) + " at " + __FILE__ + ":" + std::to_string(__LINE__); \
			LOG.Add(ErrorMessage, "FE_GL_ERROR", FE_LOG_ERROR);																		  \
			assert(ErrorMessage.c_str() && 0);																						  \
        }																															  \
	}										
#else										
	#define FE_GL_ERROR(GLCall)																										  \
	{																																  \
		GLCall;																														  \
	}
#endif // FE_GL_ERROR

// Discards errors that earlier OpenGL calls left.
#define FE_GL_CLEAR_ERRORS()				\
{											\
	while (glGetError() != GL_NO_ERROR) {}	\
}

#define FE_MAX_LIGHTS 64
#define FE_CSM_UNIT 28
#define FE_LOCAL_LIGHT_SHADOW_UNIT 27
#define FE_LOCAL_LIGHT_SHADOW_MAP_SIZE 1024
#define FE_REFLECTION_PROBE_UNIT 26
#define FE_MESH_VERSION 0.02f
#define FE_LINE_COLLECTION_VERSION 0.01f
#define FE_POINT_CLOUD_VERSION 0.01f
#define FE_TEXTURE_VERSION 0.04f
#define FE_NATIVE_SCRIPT_MODULE_VERSION 0.01f

#define FE_SIMD_ENABLED

//#define FE_OLD_LOAD
//#define FE_OLD_SAVE

//#define FE_GPUMEM_ALLOCATION_LOGGING

#define USE_OCCLUSION_CULLING