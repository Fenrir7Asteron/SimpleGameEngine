#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

#include "VulkanRenderAPI.h"
#include "DisplayWin.h"
#include "GameFramework.h"
#include "Utils/FileReader.h"
#include "InputBindingUtils.h"
#include <memory>
#include <GLFW/glfw3.h>
#include <iostream>
#include <map>
#include <ranges>
#include <cstdint>
#include <limits> 
#include <algorithm>

namespace RenderAPI::Vulkan
{
	const std::vector<char const*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};

#ifdef NDEBUG
	constexpr bool enableValidationLayers = false;
#else
	constexpr bool enableValidationLayers = true;
#endif

	constexpr int MAX_FRAMES_IN_FLIGHT = 2;

	GAMEFRAMEWORK_API VulkanRenderAPI::VulkanRenderAPI(int screenWidth, int screenHeight, DisplayWin* displayWin)
	{
		try
		{
			CreateInstance();
			SetupDebugMessenger();
			CreateSurface();
			PickPhysicalDevice();
			CreateLogicalDevice();
			CreateSwapChain();
			CreateImageViews();
			CreateGraphicsPipeline();
			CreateCommandPool();
			CreateVertexBuffer();
			CreateCommandBuffers();
			ÑreateSyncObjects();
		}
		catch (const vk::SystemError& err)
		{
			std::cerr << "Vulkan error: " << err.what() << std::endl;
			return;
		}
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateInstance()
	{
		constexpr vk::ApplicationInfo appInfo{ .pApplicationName = "First triangle",
			.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
			.pEngineName = "No Engine",
			.engineVersion = VK_MAKE_VERSION(1, 0, 0),
			.apiVersion = vk::ApiVersion14 };

		auto requiredLayers = GetRequiredLayers();
		CheckLayersAvailability(requiredLayers);

		auto requiredExtensions = GetRequiredExtensions();
		CheckExtensionsAvailability(requiredExtensions);

		vk::InstanceCreateInfo createInfo{
			.pApplicationInfo = &appInfo,
			.enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
			.ppEnabledLayerNames = requiredLayers.data(),
			.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
			.ppEnabledExtensionNames = requiredExtensions.data(),
		};

		m_instance = vk::raii::Instance(m_context, createInfo);
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::SetupDebugMessenger()
	{
		if (!enableValidationLayers) 
			return;

		vk::DebugUtilsMessageSeverityFlagsEXT severityFlags(
			vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning 
			| vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
			// | vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo
			// | vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose
		);

		vk::DebugUtilsMessageTypeFlagsEXT messageTypeFlags(
			vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral
			| vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance
			| vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
		);

		vk::DebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfoEXT{ .messageSeverity = severityFlags,
																		  .messageType = messageTypeFlags,
																		  .pfnUserCallback = &DebugCallback };

		m_debugMessenger = m_instance.createDebugUtilsMessengerEXT(debugUtilsMessengerCreateInfoEXT);

	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateSurface()
	{
		VkSurfaceKHR surface;

		if (glfwCreateWindowSurface(*m_instance, GameFramework::Instance->displayWin->window, nullptr, &surface) != 0)
			throw std::runtime_error("failed to create window surface!");

		m_surface = vk::raii::SurfaceKHR(m_instance, surface);
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::PickPhysicalDevice()
	{
		auto physicalDevices = m_instance.enumeratePhysicalDevices();

		if (physicalDevices.empty())
		{
			throw std::runtime_error("failed to find GPUs with Vulkan support!");
		}

		// Use an ordered map to automatically sort candidates by increasing score
		std::multimap<int, vk::raii::PhysicalDevice> candidates;

		for (const auto& pd : physicalDevices)
		{
			auto deviceProperties = pd.getProperties2();
			auto deviceFeatures = pd.getFeatures2();
			auto queueFamilies = pd.getQueueFamilyProperties2();
			auto availableDeviceExtensions = pd.enumerateDeviceExtensionProperties();

			std::vector<const char*> requiredDeviceExtension = { vk::KHRSwapchainExtensionName };
			int score = 0;

			// Discrete GPUs have a significant performance advantage
			if (deviceProperties.properties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
				score += 1000;
			}

			// Maximum possible size of textures affects graphics quality
			score += deviceProperties.properties.limits.maxImageDimension2D;

			// Minimal required Vulkan version is 1.3
			if (deviceProperties.properties.apiVersion <= vk::ApiVersion12)
				continue;

			bool supportsGraphics = std::ranges::any_of(queueFamilies,
				[](vk::QueueFamilyProperties2 const& family) 
			{
				return !!(family.queueFamilyProperties.queueFlags & vk::QueueFlagBits::eGraphics);
			});
			if (!supportsGraphics)
				continue;

			bool supportsAllRequiredExtensions =
				std::ranges::all_of(requiredDeviceExtension, 
					[&availableDeviceExtensions](auto const& requiredExtension)
					{
						return std::ranges::any_of(
							availableDeviceExtensions,
							[&requiredExtension](vk::ExtensionProperties const& availableExtension)
							{
								return strcmp(availableExtension.extensionName, requiredExtension) == 0;
							});
					});
			if (!supportsAllRequiredExtensions)
				continue;

			// Check if the physicalDevice supports the required features
			auto features = pd.template getFeatures2<vk::PhysicalDeviceFeatures2,
				vk::PhysicalDeviceVulkan11Features,
				vk::PhysicalDeviceVulkan13Features,
				vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
			bool supportsRequiredFeatures = 
				deviceFeatures.features.geometryShader &&
				features.template get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
				features.template get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
				features.template get<vk::PhysicalDeviceVulkan13Features>().synchronization2 &&
				features.template get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState
			;

			if (!supportsRequiredFeatures)
				continue;

			candidates.insert(std::make_pair(score, pd));
		}

		// Check if the best candidate is suitable at all
		if (!candidates.empty() && candidates.rbegin()->first > 0)
		{
			this->m_physicalDevice = candidates.rbegin()->second;
		}
		else
		{
			throw std::runtime_error("failed to find a suitable GPU!");
		}
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateLogicalDevice()
	{
		std::vector<vk::QueueFamilyProperties> queueFamilyProperties = m_physicalDevice.getQueueFamilyProperties();

		uint32_t m_queueIndex = ~0;
		for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); ++qfpIndex)
		{
			if (((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0)) 
				&& m_physicalDevice.getSurfaceSupportKHR(qfpIndex, m_surface))
			{
				m_queueIndex = qfpIndex;
				break;
			}
		}

		if (m_queueIndex == ~0)
			throw std::runtime_error("Could not find a queue for graphics and present -> terminating");

		float queuePriority = 0.5f;
		vk::DeviceQueueCreateInfo deviceQueueCreateInfo{ 
			.queueFamilyIndex = m_queueIndex,
			.queueCount = 1,
			.pQueuePriorities = &queuePriority
		};

		vk::PhysicalDeviceFeatures deviceFeatures;

		// Create a chain of feature structures
		vk::StructureChain<vk::PhysicalDeviceFeatures2,
			vk::PhysicalDeviceVulkan11Features,
			vk::PhysicalDeviceVulkan13Features,
			vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
			featureChain = {
				{},                                    
				{.shaderDrawParameters = true},        
				{.synchronization2 = true, .dynamicRendering = true},
				{.extendedDynamicState = true}
		};

		std::vector<const char*> requiredDeviceExtension = {
			vk::KHRSwapchainExtensionName,
			vk::KHRSynchronization2ExtensionName
		};

		vk::DeviceCreateInfo deviceCreateInfo{
			.pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
			.queueCreateInfoCount = 1,
			.pQueueCreateInfos = &deviceQueueCreateInfo,
			.enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtension.size()),
			.ppEnabledExtensionNames = requiredDeviceExtension.data()
		};

		m_device = vk::raii::Device(m_physicalDevice, deviceCreateInfo);
		m_graphicsQueue = vk::raii::Queue(m_device, m_queueIndex, 0);
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateSwapChain()
	{
		auto surfaceCapabilities = m_physicalDevice.getSurfaceCapabilitiesKHR(*m_surface);
		std::vector<vk::SurfaceFormatKHR> availableFormats = m_physicalDevice.getSurfaceFormatsKHR(*m_surface);
		std::vector<vk::PresentModeKHR> availablePresentModes = m_physicalDevice.getSurfacePresentModesKHR(*m_surface);

		m_swapChainSurfaceFormat = ChooseSwapSurfaceFormat(availableFormats);
		auto presentMode = ChooseSwapPresentMode(availablePresentModes);
		m_swapChainExtent = ChooseSwapExtent(surfaceCapabilities);
		uint32_t minImageCount = ChooseSwapMinImageCount(surfaceCapabilities);

		vk::SwapchainCreateInfoKHR swapChainCreateInfo
		{ 
			.surface = *m_surface,
			.minImageCount = minImageCount,
			.imageFormat = m_swapChainSurfaceFormat.format,
			.imageColorSpace = m_swapChainSurfaceFormat.colorSpace,
			.imageExtent = m_swapChainExtent,
			.imageArrayLayers = 1,
			.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
			.imageSharingMode = vk::SharingMode::eExclusive,
			.preTransform = surfaceCapabilities.currentTransform,
			.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
			.presentMode = presentMode,
			.clipped = true 
		};

		swapChainCreateInfo.oldSwapchain = nullptr;

		m_swapChain = vk::raii::SwapchainKHR(m_device, swapChainCreateInfo);
		m_swapChainImages = m_swapChain.getImages();
	}


	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateImageViews()
	{
		assert(m_swapChainImageViews.empty());

		vk::ImageViewCreateInfo imageViewCreateInfo{ .viewType = vk::ImageViewType::e2D,
												 .format = m_swapChainSurfaceFormat.format,
												 .subresourceRange = { vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 } };

		for (auto& image : m_swapChainImages)
		{
			imageViewCreateInfo.image = image;
			m_swapChainImageViews.emplace_back(m_device, imageViewCreateInfo);
		}
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateGraphicsPipeline()
	{
		auto shaderModule = CreateShaderModule(FileReader::ReadFile("Shaders/Slang/TriangleExample.spv"));
		
		vk::PipelineShaderStageCreateInfo vertShaderStageInfo
		{ 
			.stage = vk::ShaderStageFlagBits::eVertex, 
			.module = shaderModule,  
			.pName = "vertMain" 
		};

		vk::PipelineShaderStageCreateInfo fragShaderStageInfo
		{
			.stage = vk::ShaderStageFlagBits::eFragment,
			.module = shaderModule,
			.pName = "fragMain"
		};

		vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

		auto bindingDescription = InputBindingUtils::GetBindingDescription();
		auto attributeDescriptions = InputBindingUtils::GetAttributeDescriptions();
		vk::PipelineVertexInputStateCreateInfo vertexInputInfo
		{ 
			.vertexBindingDescriptionCount = 1,
			.pVertexBindingDescriptions = &bindingDescription,
			.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
			.pVertexAttributeDescriptions = attributeDescriptions.data() 
		};

		vk::PipelineInputAssemblyStateCreateInfo inputAssembly{ .topology = vk::PrimitiveTopology::eTriangleList };

		std::vector<vk::DynamicState> dynamicStates = { vk::DynamicState::eScissor, vk::DynamicState::eViewport };
		vk::PipelineDynamicStateCreateInfo dynamicState
		{ 
			.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
			.pDynamicStates = dynamicStates.data() 
		};

		vk::PipelineViewportStateCreateInfo viewportState{ .viewportCount = 1, .scissorCount = 1 };

		vk::PipelineRasterizationStateCreateInfo rasterizer
		{
			.depthClampEnable = vk::False,
			.rasterizerDiscardEnable = vk::False,
			.polygonMode = vk::PolygonMode::eFill,
			.cullMode = vk::CullModeFlagBits::eBack,
			.frontFace = vk::FrontFace::eClockwise,
			.depthBiasEnable = vk::False,
			.lineWidth = 1.0f 
		};

		vk::PipelineMultisampleStateCreateInfo multisampling
		{
			.rasterizationSamples = vk::SampleCountFlagBits::e1,
			.sampleShadingEnable = vk::False 
		};

		vk::PipelineColorBlendAttachmentState colorBlendAttachment
		{
			.blendEnable = vk::True,
			.srcColorBlendFactor = vk::BlendFactor::eSrcAlpha,
			.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha,
			.colorBlendOp = vk::BlendOp::eAdd,
			.srcAlphaBlendFactor = vk::BlendFactor::eOne,
			.dstAlphaBlendFactor = vk::BlendFactor::eZero,
			.alphaBlendOp = vk::BlendOp::eAdd,
			.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
		};

		vk::PipelineColorBlendStateCreateInfo colorBlending
		{
			.logicOpEnable = vk::False, 
			.logicOp = vk::LogicOp::eCopy, 
			.attachmentCount = 1, 
			.pAttachments = &colorBlendAttachment 
		};

		vk::PipelineLayoutCreateInfo pipelineLayoutInfo{ .setLayoutCount = 0, .pushConstantRangeCount = 0 };
		m_pipelineLayout = vk::raii::PipelineLayout(m_device, pipelineLayoutInfo);

		vk::PipelineRenderingCreateInfo pipelineRenderingCreateInfo
		{ 
			.colorAttachmentCount = 1, 
			.pColorAttachmentFormats = &m_swapChainSurfaceFormat.format 
		};

		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain = 
		{
			{
				.stageCount = 2,
				 .pStages = shaderStages,
				 .pVertexInputState = &vertexInputInfo,
				 .pInputAssemblyState = &inputAssembly,
				 .pViewportState = &viewportState,
				 .pRasterizationState = &rasterizer,
				 .pMultisampleState = &multisampling,
				 .pColorBlendState = &colorBlending,
				 .pDynamicState = &dynamicState,
				 .layout = m_pipelineLayout,
				 .renderPass = nullptr
			},
			pipelineRenderingCreateInfo
		};

		m_graphicsPipeline = vk::raii::Pipeline(m_device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateCommandPool()
	{
		vk::CommandPoolCreateInfo poolInfo
		{ 
			.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
			.queueFamilyIndex = m_queueIndex
		};

		m_commandPool = vk::raii::CommandPool(m_device, poolInfo);
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateVertexBuffer()
	{
		m_vertices = {
			{{0.0f, -0.5f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 0.0f}, {}, {}},
			{{0.5f, 0.5f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {}, {}},
			{{-0.5f, 0.5f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {}, {}},

			{{0.5f, 0.5f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {}, {}},
			{{0.0f, 0.8f, 0.0f, 1.0f}, {0.5f, 0.5f, 0.5f, 0.0f}, {}, {}},
			{{-0.5f, 0.5f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {}, {}},
		};

		vk::BufferCreateInfo bufferInfo{ .size = sizeof(m_vertices[0]) * m_vertices.size(),
								.usage = vk::BufferUsageFlagBits::eVertexBuffer,
								.sharingMode = vk::SharingMode::eExclusive };

		m_vertexBuffer = vk::raii::Buffer(m_device, bufferInfo);

		vk::MemoryRequirements memRequirements = m_vertexBuffer.getMemoryRequirements();
		vk::MemoryAllocateInfo memoryAllocateInfo
		{
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = FindMemoryType(memRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent)
		};

		m_vertexBufferMemory = vk::raii::DeviceMemory(m_device, memoryAllocateInfo);
		m_vertexBuffer.bindMemory(*m_vertexBufferMemory, 0);

		void* data = m_vertexBufferMemory.mapMemory(0, bufferInfo.size);
		memcpy(data, m_vertices.data(), bufferInfo.size);
		m_vertexBufferMemory.unmapMemory();
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CreateCommandBuffers()
	{
		vk::CommandBufferAllocateInfo allocInfo
		{ 
			.commandPool = m_commandPool,
			.level = vk::CommandBufferLevel::ePrimary,
			.commandBufferCount = MAX_FRAMES_IN_FLIGHT
		};

		m_commandBuffers = vk::raii::CommandBuffers(m_device, allocInfo);
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::ÑreateSyncObjects()
	{
		assert(m_presentCompleteSemaphores.empty() 
			&& m_renderFinishedSemaphores.empty() 
			&& m_inFlightFences.empty());

		for (size_t i = 0; i < m_swapChainImages.size(); i++)
		{
			m_renderFinishedSemaphores.emplace_back(m_device, vk::SemaphoreCreateInfo());
		}

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			m_presentCompleteSemaphores.emplace_back(m_device, vk::SemaphoreCreateInfo());
			m_inFlightFences.emplace_back(m_device, vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
		}
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::RecreateSwapChain()
	{
		int width = 0, height = 0;
		glfwGetFramebufferSize(GameFramework::Instance->displayWin->window, &width, &height);
		while ((width == 0 || height == 0) && !glfwWindowShouldClose(GameFramework::Instance->displayWin->window)) {
			glfwGetFramebufferSize(GameFramework::Instance->displayWin->window, &width, &height);
			glfwWaitEvents();
		}
		if (glfwWindowShouldClose(GameFramework::Instance->displayWin->window)) {
			return;
		}

		m_device.waitIdle();

		CleanupSwapChain();

		CreateSwapChain();
		CreateImageViews();
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CleanupSwapChain()
	{
		m_swapChainImageViews.clear();
		m_swapChain = nullptr;
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::Render(float deltaTime)
	{
		auto fenceResult = m_device.waitForFences(*m_inFlightFences[m_frameIndex], vk::True, UINT64_MAX);

		if (fenceResult != vk::Result::eSuccess)
		{
			throw std::runtime_error("failed to wait for fence!");
		}

		auto [result, imageIndex] =
			m_swapChain.acquireNextImage(UINT64_MAX, *m_presentCompleteSemaphores[m_frameIndex], nullptr);

		if (result == vk::Result::eErrorOutOfDateKHR)
		{
			RecreateSwapChain();
			return;
		}
		if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
		{
			assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
			throw std::runtime_error("failed to acquire swap chain image!");
		}

		m_device.resetFences(*m_inFlightFences[m_frameIndex]);

		RecordCommandBuffer(imageIndex);

		m_graphicsQueue.waitIdle();

		vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
		const vk::SubmitInfo   submitInfo{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*m_presentCompleteSemaphores[m_frameIndex],
			.pWaitDstStageMask = &waitDestinationStageMask,
			.commandBufferCount = 1,
			.pCommandBuffers = &*m_commandBuffers[m_frameIndex],
			.signalSemaphoreCount = 1,
			.pSignalSemaphores = &*m_renderFinishedSemaphores[imageIndex]
		};

		m_graphicsQueue.submit(submitInfo, *m_inFlightFences[m_frameIndex]);

		const vk::PresentInfoKHR presentInfoKHR{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*m_renderFinishedSemaphores[imageIndex],
			.swapchainCount = 1,
			.pSwapchains = &*m_swapChain,
			.pImageIndices = &imageIndex
		};

		result = m_graphicsQueue.presentKHR(presentInfoKHR);

		if ((result == vk::Result::eSuboptimalKHR) || (result == vk::Result::eErrorOutOfDateKHR) || m_framebufferResized)
		{
			m_framebufferResized = false;
			RecreateSwapChain();
		}
		else
		{
			assert(result == vk::Result::eSuccess);
		}

		m_frameIndex = (m_frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::Release()
	{
		m_device.waitIdle();

		CleanupSwapChain();
	}

	GAMEFRAMEWORK_API std::vector<const char*> VulkanRenderAPI::GetRequiredExtensions()
	{
		// Get the required instance extensions from GLFW.
		uint32_t glfwExtensionCount = 0;
		auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		std::vector extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

		if (enableValidationLayers)
		{
			extensions.push_back(vk::EXTDebugUtilsExtensionName);
		}

		return extensions;
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CheckExtensionsAvailability(std::vector<const char*> requiredExtensions)
	{
		auto extensionProperties = m_context.enumerateInstanceExtensionProperties();

		std::cout << "available extensions:\n";

		for (const auto& extension : extensionProperties) {
			std::cout << '\t' << extension.extensionName << '\n';
		}

		std::cout << "\nrequired extensions:\n";

		for (const auto& extension : requiredExtensions) {
			std::cout << '\t' << extension << '\n';
		}

		// Check if the required extensions are supported by the Vulkan implementation.
		for (uint32_t i = 0; i < requiredExtensions.size(); ++i)
		{
			if (std::ranges::none_of(extensionProperties,
				[extension = requiredExtensions[i]](auto const& extensionProperty)
				{ return strcmp(extensionProperty.extensionName, extension) == 0; }))
			{
				throw std::runtime_error("Required extension not supported: " + std::string(requiredExtensions[i]));
			}
		}

		std::cout << "\n---------------------------------\n";
	}

	GAMEFRAMEWORK_API std::vector<const char*> VulkanRenderAPI::GetRequiredLayers()
	{
		std::vector<const char*> requiredLayers;

		if (enableValidationLayers)
		{
			requiredLayers.assign(validationLayers.begin(), validationLayers.end());
		}

		return requiredLayers;
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::CheckLayersAvailability(std::vector<const char*> requiredLayers)
	{
		auto layerProperties = m_context.enumerateInstanceLayerProperties();

		std::cout << "\navailable layers:\n";

		for (const auto& layer : layerProperties) {
			std::cout << '\t' << layer.layerName << '\n';
		}

		std::cout << "\nrequired layers:\n";

		for (const auto& layer : requiredLayers) {
			std::cout << '\t' << layer << '\n';
		}

		// Check if the required layers are supported by the Vulkan implementation.
		for (uint32_t i = 0; i < requiredLayers.size(); ++i)
		{
			if (std::ranges::none_of(layerProperties,
				[layer = requiredLayers[i]](auto const& layerProperty)
				{ return strcmp(layerProperty.layerName, layer) == 0; }))
			{
				throw std::runtime_error("Required layer not supported: " + std::string(requiredLayers[i]));
			}
		}

		std::cout << "\n---------------------------------\n";
	}

	GAMEFRAMEWORK_API vk::SurfaceFormatKHR VulkanRenderAPI::ChooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const& availableFormats)
	{
		assert(!availableFormats.empty());

		const auto formatIt = std::ranges::find_if(
			availableFormats,
			[](const auto& format) { return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; });

		return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
	}

	GAMEFRAMEWORK_API vk::PresentModeKHR VulkanRenderAPI::ChooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& availablePresentModes)
	{
		assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) {return presentMode == vk::PresentModeKHR::eFifo; }));

		return std::ranges::any_of(availablePresentModes, [](auto presentMode) 
			{ return presentMode == vk::PresentModeKHR::eMailbox; }) 
			? vk::PresentModeKHR::eMailbox : vk::PresentModeKHR::eFifo;
	}

	GAMEFRAMEWORK_API vk::Extent2D VulkanRenderAPI::ChooseSwapExtent(vk::SurfaceCapabilitiesKHR const& capabilities)
	{
		// currentExtent is only set to the special "undefined" value described above
		// when the window manager lets us choose the extent ourselves; any other value
		// means the surface already dictates a fixed extent that we must use as-is.
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return capabilities.currentExtent;
		}

		int width, height;
		glfwGetFramebufferSize(GameFramework::Instance->displayWin->window, &width, &height);

		return {
			std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
			std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
		};
	}

	GAMEFRAMEWORK_API uint32_t VulkanRenderAPI::ChooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const& capabilities)
	{
		auto minImageCount = std::max(3u, capabilities.minImageCount);
		if ((0 < capabilities.maxImageCount) && (capabilities.maxImageCount < minImageCount))
		{
			minImageCount = capabilities.maxImageCount;
		}
		return minImageCount;
	}

	GAMEFRAMEWORK_API vk::raii::ShaderModule VulkanRenderAPI::CreateShaderModule(const std::vector<char>& code) const
	{
		vk::ShaderModuleCreateInfo createInfo
		{
			.codeSize = code.size() * sizeof(char),
			.pCode = reinterpret_cast<const uint32_t*>(code.data())
		};

		vk::raii::ShaderModule shaderModule{ m_device, createInfo };

		return shaderModule;
	}

	GAMEFRAMEWORK_API uint32_t VulkanRenderAPI::FindMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties)
	{
		vk::PhysicalDeviceMemoryProperties memProperties = m_physicalDevice.getMemoryProperties();

		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
		{
			if ((typeFilter & (1 << i)) 
				&& (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
			{
				return i;
			}
		}

		throw std::runtime_error("failed to find suitable memory type!");
	}

	GAMEFRAMEWORK_API void VulkanRenderAPI::RecordCommandBuffer(uint32_t imageIndex)
	{
		auto& commandBuffer = m_commandBuffers[m_frameIndex];

		commandBuffer.begin({});

		// Before starting rendering, transition the swapchain image to vk::ImageLayout::eColorAttachmentOptimal
		TransitionImageLayout(
			imageIndex,
			vk::ImageLayout::eUndefined,
			vk::ImageLayout::eColorAttachmentOptimal,
			{},                                                 // srcAccessMask (no need to wait for previous operations)
			vk::AccessFlagBits2::eColorAttachmentWrite,         // dstAccessMask
			vk::PipelineStageFlagBits2::eColorAttachmentOutput,  // srcStage
			vk::PipelineStageFlagBits2::eColorAttachmentOutput   // dstStage
		);

		vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
		vk::RenderingAttachmentInfo attachmentInfo = {
			.imageView = m_swapChainImageViews[imageIndex],
			.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eStore,
			.clearValue = clearColor 
		};

		vk::RenderingInfo renderingInfo = {
			.renderArea = {.offset = {0, 0}, .extent = m_swapChainExtent},
			.layerCount = 1,
			.colorAttachmentCount = 1,
			.pColorAttachments = &attachmentInfo 
		};

		commandBuffer.beginRendering(renderingInfo);

		commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, *m_graphicsPipeline);

		commandBuffer.bindVertexBuffers(0, *m_vertexBuffer, { 0 });

		commandBuffer.setViewport(0, vk::Viewport(0.0f, 0.0f, static_cast<float>(m_swapChainExtent.width), static_cast<float>(m_swapChainExtent.height), 0.0f, 1.0f));
		commandBuffer.setScissor(0, vk::Rect2D(vk::Offset2D(0, 0), m_swapChainExtent));

		commandBuffer.draw(static_cast<uint32_t>(m_vertices.size()),
			1, 0, 0);

		commandBuffer.endRendering();

		TransitionImageLayout(
			imageIndex,
			vk::ImageLayout::eColorAttachmentOptimal,
			vk::ImageLayout::ePresentSrcKHR,
			vk::AccessFlagBits2::eColorAttachmentWrite,         // srcAccessMask
			{},                                                 // dstAccessMask
			vk::PipelineStageFlagBits2::eColorAttachmentOutput,  // srcStage
			vk::PipelineStageFlagBits2::eBottomOfPipe   // dstStage
		);

		commandBuffer.end();
	}

	void VulkanRenderAPI::TransitionImageLayout(
		uint32_t                imageIndex,
		vk::ImageLayout         old_layout,
		vk::ImageLayout         new_layout,
		vk::AccessFlags2        src_access_mask,
		vk::AccessFlags2        dst_access_mask,
		vk::PipelineStageFlags2 src_stage_mask,
		vk::PipelineStageFlags2 dst_stage_mask)
	{
		vk::ImageMemoryBarrier2 barrier = {
			.srcStageMask = src_stage_mask,
			.srcAccessMask = src_access_mask,
			.dstStageMask = dst_stage_mask,
			.dstAccessMask = dst_access_mask,
			.oldLayout = old_layout,
			.newLayout = new_layout,
			.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.image = m_swapChainImages[imageIndex],
			.subresourceRange = {
				   .aspectMask = vk::ImageAspectFlagBits::eColor,
				   .baseMipLevel = 0,
				   .levelCount = 1,
				   .baseArrayLayer = 0,
				   .layerCount = 1} };

		vk::DependencyInfo dependency_info = {
			.dependencyFlags = {},
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &barrier };

		m_commandBuffers[m_frameIndex].pipelineBarrier2(dependency_info);
	}

	GAMEFRAMEWORK_API VKAPI_ATTR vk::Bool32 VKAPI_CALL VulkanRenderAPI::DebugCallback(
		vk::DebugUtilsMessageSeverityFlagBitsEXT	  severity, 
		vk::DebugUtilsMessageTypeFlagsEXT			  type, 
		const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData,
		void* pUserData)
	{
		/*if (severity <= vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo)
			return;*/

		std::cerr << "validation layer: type " << to_string(type) << " msg: " << pCallbackData->pMessage << std::endl;

		return vk::False;
	}
}