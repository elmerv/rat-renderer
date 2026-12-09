// Shared by shader.slang and compute.slang.
// Must match UniformBufferObject in src/GpuTypes.h.

static const int MAX_LIGHTS = 20;
static const int MAX_2D_SHADOWS = 4;      // must match VulkanCommon.h
static const int MAX_POINT_SHADOWS = 4;   // must match VulkanCommon.h

enum LightType : uint {
	Directional = 0,
	Point = 1,
	Spot = 2,
};


struct Light {
	float3 position;
	float innerCone;
	float3 color;
	float intensity;
	float3 direction;
	float outerCone;
	LightType type;
	int shadowIndex;   // slot in shadowMaps[] (dir/spot) or pointShadowMaps[] (point), -1 = no shadow
};

struct UniformBuffer {
    float4x4 model;
    float4x4 view;
    float4x4 proj;
	float4x4 shadowMatrices[MAX_2D_SHADOWS];   // viewProj of each 2D shadow slot
    float3 cameraPosition;
    float deltaTime;
    int lightCount;
	float pointShadowNear;
	float pointShadowFar;
    Light lights[MAX_LIGHTS];
};
