#pragma once

#include "Particles.h"
#include "Scene.h"
#include "Swapchain.h"
#include "VulkanContext.h"

struct UniformBufferObject;

// One render from a light's point of view: a camera matrix and the image it draws into.
// Directional and spot lights make 1 view each, point lights make 6 (one per cube face).
struct ShadowView
{
	glm::mat4     viewProj;
	vk::ImageView target;   // plain handle, not raii: the ShadowMap / PointShadowMap owns the view
	uint32_t      size;     // width = height of the target, for the viewport and render area
};

// The shadow of one directional or spot light: one 2D depth image.
struct ShadowMap
{
	vk::raii::Image        image  = nullptr;
	vk::raii::DeviceMemory memory = nullptr;
	vk::raii::ImageView    view   = nullptr;   // written in the shadow pass and sampled in the main pass
};

// The shadow of one point light: one cube depth image (6 layers = 6 faces).
struct PointShadowMap
{
	vk::raii::Image                  image    = nullptr;
	vk::raii::DeviceMemory           memory   = nullptr;
	vk::raii::ImageView              cubeView = nullptr;   // all 6 layers as a cube: sampled by direction in the main pass
	std::vector<vk::raii::ImageView> faceViews;            // 1 layer each: the depth attachment for each face's render
};

// Owns the window and frame loop: per-frame uniforms, descriptors, render targets,
// synchronization and command recording. Members are destroyed in reverse order,
// so ctx (declared first) outlives everything that uses the device.


class RatRenderer
{
  public:
	void run();

  private:
	GLFWwindow   *window = nullptr;
	VulkanContext ctx;
	Swapchain     swapchain;

	// mesh pipeline
	vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;
	vk::raii::PipelineLayout      pipelineLayout      = nullptr;
	vk::raii::Pipeline            graphicsPipeline    = nullptr;
	vk::raii::Sampler             textureSampler      = nullptr;

	vk::raii::Pipeline shadowPipeline = nullptr; 
	vk::raii::Sampler shadowSampler = nullptr;

	// render targets (MSAA color resolves into the swapchain image)
	vk::raii::Image        colorImage       = nullptr;
	vk::raii::DeviceMemory colorImageMemory = nullptr;
	vk::raii::ImageView    colorImageView   = nullptr;
	vk::raii::Image        depthImage       = nullptr;
	vk::raii::DeviceMemory depthImageMemory = nullptr;
	vk::raii::ImageView    depthImageView   = nullptr;

	// shadows: every slot is created at startup (MAX_2D_SHADOWS / MAX_POINT_SHADOWS in VulkanCommon.h)
	static constexpr uint32_t SHADOW_MAP_SIZE   = 2048;
	static constexpr uint32_t POINT_SHADOW_SIZE = 1024;
	static constexpr float    POINT_SHADOW_NEAR = 0.1f;
	static constexpr float    POINT_SHADOW_FAR  = 25.0f;   // point light shadows reach this far
	vk::Format                  shadowFormat = vk::Format::eD32Sfloat;
	std::vector<ShadowMap>      shadowMaps;        // directional + spot slots
	std::vector<PointShadowMap> pointShadowMaps;   // point slots

	// Rebuilt every frame by buildShadowViews, before recording.
	std::vector<ShadowView> shadowViews;
	uint32_t                used2DShadows    = 0;   // slots 0..used-1 are rendered this frame
	uint32_t                usedPointShadows = 0;

	// per-frame uniforms
	std::vector<vk::raii::Buffer>       uniformBuffers;
	std::vector<vk::raii::DeviceMemory> uniformBuffersMemory;
	std::vector<void *>                 uniformBuffersMapped;

	// declared before scene/particles so their descriptor sets are freed first
	vk::raii::DescriptorPool descriptorPool = nullptr;

	Scene          scene;
	ParticleSystem particles;

	// commands and sync
	std::vector<vk::raii::CommandBuffer> commandBuffers;
	std::vector<vk::raii::CommandBuffer> computeCommandBuffers;
	std::vector<vk::raii::Semaphore>     presentCompleteSemaphores;
	std::vector<vk::raii::Semaphore>     renderFinishedSemaphores;
	std::vector<vk::raii::Fence>         inFlightFences;
	std::vector<vk::raii::Semaphore>     computeFinishedSemaphores;
	std::vector<vk::raii::Fence>         computeInFlightFences;

	uint32_t frameIndex         = 0;
	uint32_t semaphoreIndex     = 0;
	bool     framebufferResized = false;

	// setup
	void		initImGui();
	void        initWindow();
	static void framebufferResizeCallback(GLFWwindow *window, int width, int height);
	void        initVulkan();
	void        createDescriptorSetLayout();
	void        createGraphicsPipeline();
	void        createColorResources();
	void        createDepthResources();
	void		createShadowResources();
	void        createTextureSampler();
	void        createUniformBuffers();
	void        createDescriptorPool();
	void        createMeshDescriptorSets(Mesh &mesh);
	void        createCommandBuffers();
	void        createSyncObjects();
	void		createShadowPipeline();

	// per frame
	void mainLoop();
	void drawFrame();
	void updateUniformBuffer(uint32_t currentImage);
	void recordCommandBuffer(uint32_t imageIndex, vk::raii::CommandBuffer &commandBuffer);
	void recordMainPass(uint32_t imageIndex, vk::raii::CommandBuffer &commandBuffer);
	void recreateSwapChain();

	// Gives each light a shadow slot (sets ubo.lights[i].shadowIndex) and fills shadowViews.
	void buildShadowViews(UniformBufferObject &ubo);
	// Renders every entry of shadowViews into its target.
	void recordShadowViews(vk::raii::CommandBuffer &commandBuffer);

	void cleanup();
};
