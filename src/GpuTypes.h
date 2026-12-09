#pragma once

#include "VulkanCommon.h"
#include "Lights.h"

#include <cstddef>

// Structs whose memory layout must match the shaders.
// UniformBufferObject mirrors the UniformBuffer struct in shaders/common.slang.

struct UniformBufferObject
{
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 proj;
	glm::mat4 shadowMatrices[MAX_2D_SHADOWS];   // viewProj of each 2D shadow slot (dir/spot), indexed by Light::shadowIndex
	glm::vec3 cameraPosition;
	float     deltaTime;
	int       lightCount;
	float     pointShadowNear;                  // the near/far planes the point shadow cubes were rendered with
	float     pointShadowFar;
	uint32_t  pad0;
	Light     lights[MAX_LIGHTS];
};

// The shader reads these with std140 rules: a struct array starts on a 16-byte boundary,
// and each Light takes exactly 64 bytes. If these fail, the C++ and shader structs disagree.
static_assert(sizeof(Light) == 64, "Light must be 64 bytes to match the shader");
static_assert(offsetof(UniformBufferObject, lights) % 16 == 0, "lights[] must start on a 16-byte boundary");

struct MeshPushConstants
{
	glm::mat4 modelMatrix;
	glm::mat4 normalMatrix;
};

// Pushed per mesh in the shadow passes. Same size as MeshPushConstants, so the same
// pipeline layout (one 128-byte push range) works for both.
struct ShadowPushConstants
{
	glm::mat4 modelMatrix;
	glm::mat4 lightViewProj;   // the shadow view's camera; the shader reads it from the second slot
};
static_assert(sizeof(ShadowPushConstants) == sizeof(MeshPushConstants), "both must fit the same push constant range");
