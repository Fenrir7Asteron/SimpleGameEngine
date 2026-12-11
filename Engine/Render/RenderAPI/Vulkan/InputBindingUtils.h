#pragma once
#include "GameFrameworkExports.h"
#include <array>

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#	include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif

//namespace vk
//{
//	struct VertexInputBindingDescription;
//	class VertexInputAttributeDescription;
//}
class Vertex;

namespace RenderAPI::Vulkan
{
	class InputBindingUtils
	{
	public:
		GAMEFRAMEWORK_API static vk::VertexInputBindingDescription GetBindingDescription();
		GAMEFRAMEWORK_API static std::array<vk::VertexInputAttributeDescription, 4> GetAttributeDescriptions();
	};
}
