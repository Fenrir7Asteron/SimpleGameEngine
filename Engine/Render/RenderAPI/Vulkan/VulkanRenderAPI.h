#pragma once
#include "Render/RenderAPI/RenderAPI.h"
#include <string>
#include <vector>

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#	include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif

class DisplayWin;
class Vertex;

namespace RenderAPI::Vulkan
{
	class VulkanRenderAPI : public RenderAPI
	{
	public:
		GAMEFRAMEWORK_API VulkanRenderAPI(int screenWidth, int screenHeight, DisplayWin* displayWin);

		// Inherited via RenderAPI
		GAMEFRAMEWORK_API void Render(float deltaTime) override;
		GAMEFRAMEWORK_API void Release() override;

	private:
		GAMEFRAMEWORK_API void CreateInstance();
		GAMEFRAMEWORK_API void SetupDebugMessenger();
		GAMEFRAMEWORK_API void CreateSurface();
		GAMEFRAMEWORK_API void PickPhysicalDevice();
		GAMEFRAMEWORK_API void CreateLogicalDevice();
		GAMEFRAMEWORK_API void CreateSwapChain();
		GAMEFRAMEWORK_API void CreateImageViews();
		GAMEFRAMEWORK_API void CreateGraphicsPipeline();
		GAMEFRAMEWORK_API void CreateCommandPool();
		GAMEFRAMEWORK_API void CreateVertexBuffer();
		GAMEFRAMEWORK_API void CreateCommandBuffers();
		GAMEFRAMEWORK_API void ÑreateSyncObjects();

		GAMEFRAMEWORK_API void RecreateSwapChain();
		GAMEFRAMEWORK_API void CleanupSwapChain();

		GAMEFRAMEWORK_API std::vector<const char*> GetRequiredExtensions();
		GAMEFRAMEWORK_API void CheckExtensionsAvailability(std::vector<const char*> requiredExtensions);

		GAMEFRAMEWORK_API std::vector<const char*> GetRequiredLayers();
		GAMEFRAMEWORK_API void CheckLayersAvailability(std::vector<const char*> requiredLayers);

		GAMEFRAMEWORK_API vk::SurfaceFormatKHR ChooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const& availableFormats);
		GAMEFRAMEWORK_API vk::PresentModeKHR ChooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& availablePresentModes);
		GAMEFRAMEWORK_API vk::Extent2D ChooseSwapExtent(vk::SurfaceCapabilitiesKHR const& capabilities);
		GAMEFRAMEWORK_API uint32_t ChooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const& capabilities);

		GAMEFRAMEWORK_API [[nodiscard]] vk::raii::ShaderModule CreateShaderModule(const std::vector<char>& code) const;

		GAMEFRAMEWORK_API uint32_t FindMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties);

		GAMEFRAMEWORK_API void RecordCommandBuffer(uint32_t imageIndex);
		GAMEFRAMEWORK_API void TransitionImageLayout(
			uint32_t                imageIndex,
			vk::ImageLayout         old_layout,
			vk::ImageLayout         new_layout,
			vk::AccessFlags2        src_access_mask,
			vk::AccessFlags2        dst_access_mask,
			vk::PipelineStageFlags2 src_stage_mask,
			vk::PipelineStageFlags2 dst_stage_mask);

		GAMEFRAMEWORK_API static VKAPI_ATTR vk::Bool32 VKAPI_CALL DebugCallback(
			vk::DebugUtilsMessageSeverityFlagBitsEXT      severity,
			vk::DebugUtilsMessageTypeFlagsEXT             type,
			const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
			void* pUserData);

		vk::raii::Context  m_context;
		vk::raii::Instance m_instance = nullptr;
		vk::raii::DebugUtilsMessengerEXT m_debugMessenger = nullptr;
		vk::raii::SurfaceKHR m_surface = nullptr;
		vk::raii::PhysicalDevice m_physicalDevice = nullptr;
		vk::raii::Device m_device = nullptr;
		vk::raii::Queue m_graphicsQueue = nullptr;
		uint32_t m_queueIndex;

		vk::raii::SwapchainKHR m_swapChain = nullptr;
		std::vector<vk::Image> m_swapChainImages;
		std::vector<vk::raii::ImageView> m_swapChainImageViews;
		vk::SurfaceFormatKHR m_swapChainSurfaceFormat;
		vk::Extent2D m_swapChainExtent;

		vk::raii::PipelineLayout m_pipelineLayout = nullptr;
		vk::raii::Pipeline m_graphicsPipeline = nullptr;
		vk::raii::CommandPool m_commandPool = nullptr;
		std::vector<vk::raii::CommandBuffer> m_commandBuffers;

		std::vector<Vertex> m_vertices;
		vk::raii::Buffer m_vertexBuffer = nullptr;
		vk::raii::DeviceMemory m_vertexBufferMemory = nullptr;

		std::vector<vk::raii::Semaphore> m_presentCompleteSemaphores;
		std::vector<vk::raii::Semaphore> m_renderFinishedSemaphores;
		std::vector<vk::raii::Fence>     m_inFlightFences;

		uint32_t m_frameIndex = 0;
	};
}

