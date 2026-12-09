#pragma once
#include <cstdint>
#include <glm/glm.hpp>

enum class LightType : uint32_t {
	Directional = 0,
	Point = 1,
	Spot = 2,
};

struct Light {
	glm::vec3 position;
	float innerCone;
	glm::vec3 color;
	float intensity;
	glm::vec3 direction;
	float outerCone;
	LightType type;
	// Which shadow slot this light uses this frame, -1 = no shadow.
	// Directional/spot: index into the 2D shadow maps. Point: index into the cube shadow maps.
	// Filled in by the renderer every frame (RatRenderer::buildShadowViews).
	int32_t  shadowIndex = -1;
	uint32_t pad[2];
};

